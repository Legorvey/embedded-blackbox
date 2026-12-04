#include "bb_mpu6050_acq.h"

#include <string.h>

#ifndef BB_IMU_HOST_TEST
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "bb_mpu_acq";

_Static_assert((configTICK_RATE_HZ >= 200U) && ((configTICK_RATE_HZ % 200U) == 0U),
               "FreeRTOS tick rate must represent 5 ms phase and 10 ms period exactly");
#endif

#ifndef BB_IMU_HOST_TEST
#define BB_MPU_ACQ_TICK_HZ ((uint32_t)configTICK_RATE_HZ)
#define BB_MPU_ACQ_MAX_PRIO ((uint32_t)configMAX_PRIORITIES)
#define BB_MPU_ACQ_NO_AFFINITY ((int32_t)tskNO_AFFINITY)
#else
#define BB_MPU_ACQ_TICK_HZ 1000U
#define BB_MPU_ACQ_MAX_PRIO 25U
#define BB_MPU_ACQ_NO_AFFINITY (-1)
#endif

void bb_mpu6050_acq_build_sample_msg(const bb_mpu6050_sample_t *sample,
                                     esp_err_t read_err,
                                     uint64_t fallback_ts_us,
                                     bb_core_sensor_id_t core_sensor,
                                     uint8_t storage_sensor_id,
                                     bb_sample_msg_t *out_msg)
{
    if (out_msg == NULL) {
        return;
    }

    memset(out_msg, 0, sizeof(*out_msg));
    out_msg->core_sensor       = core_sensor;
    out_msg->storage_sensor_id = storage_sensor_id;

    if (read_err == ESP_OK && sample != NULL && sample->timestamp_us >= 0) {
        out_msg->valid            = 1U;
        out_msg->flags            = (uint8_t)(BB_SAMPLE_FLAG_ACCEL_VALID |
                                              BB_SAMPLE_FLAG_GYRO_VALID |
                                              BB_SAMPLE_FLAG_TEMP_VALID);
        out_msg->acq_timestamp_us = (uint64_t)sample->timestamp_us;
        out_msg->accel_mg[0]      = sample->accel_x_mg;
        out_msg->accel_mg[1]      = sample->accel_y_mg;
        out_msg->accel_mg[2]      = sample->accel_z_mg;
        out_msg->gyro_mdps[0]     = sample->gyro_x_mdps;
        out_msg->gyro_mdps[1]     = sample->gyro_y_mdps;
        out_msg->gyro_mdps[2]     = sample->gyro_z_mdps;
        out_msg->read_err         = (int32_t)ESP_OK;
        out_msg->temp_c_x100      = sample->temp_c_x100;
    } else {
        out_msg->valid            = 0U;
        out_msg->flags            = (uint8_t)BB_SAMPLE_FLAG_READ_ERR;
        out_msg->acq_timestamp_us = fallback_ts_us;
        out_msg->read_err         = (read_err != ESP_OK)
                                        ? (int32_t)read_err
                                        : (int32_t)ESP_ERR_INVALID_STATE;
    }
}

void bb_mpu6050_acq_step(const bb_imu_acq_task_config_t *cfg,
                         bb_mpu6050_read_fn_t read_fn,
                         bb_mpu6050_enqueue_fn_t enqueue_fn,
                         bb_mpu6050_time_us_fn_t time_us_fn,
                         bb_imu_acq_stats_t *io_stats)
{
    if (cfg == NULL || read_fn == NULL || enqueue_fn == NULL ||
        time_us_fn == NULL || io_stats == NULL) {
        return;
    }

    bb_mpu6050_sample_t sample;
    memset(&sample, 0, sizeof(sample));

    int64_t t0 = time_us_fn();
    esp_err_t err = read_fn(&sample);
    int64_t t1 = time_us_fn();

    io_stats->read_attempts++;
    if (t1 > t0) {
        int64_t delta = t1 - t0;
        uint32_t dur_us = (delta > (int64_t)UINT32_MAX) ? UINT32_MAX : (uint32_t)delta;
        if (dur_us > io_stats->max_read_us) {
            io_stats->max_read_us = dur_us;
        }
    }

    if (err == ESP_OK && sample.timestamp_us >= 0) {
        io_stats->read_ok++;
    } else {
        io_stats->read_errors++;
    }

    uint64_t fallback_ts = (t1 >= 0) ? (uint64_t)t1 : 0ULL;
    bb_sample_msg_t msg;
    bb_mpu6050_acq_build_sample_msg(&sample,
                                    err,
                                    fallback_ts,
                                    cfg->core_sensor,
                                    cfg->storage_sensor_id,
                                    &msg);

    if (enqueue_fn(cfg->sample_queue, &msg)) {
        io_stats->samples_sent++;
    } else {
        io_stats->queue_drops++;
    }
}

esp_err_t bb_mpu6050_acq_validate_config(const bb_imu_acq_task_config_t *cfg)
{
    if (cfg == NULL || cfg->sample_queue == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->core_sensor != BB_SENSOR_0 && cfg->core_sensor != BB_SENSOR_1) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->storage_sensor_id == 0U) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->core_id != 0 && cfg->core_id != 1 && cfg->core_id != BB_MPU_ACQ_NO_AFFINITY) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->priority == 0U || cfg->priority >= BB_MPU_ACQ_MAX_PRIO) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->stack_bytes < 2048U) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->period_ms == 0U || cfg->phase_offset_ms >= cfg->period_ms) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->io_timeout_ms == 0U || cfg->io_timeout_ms > cfg->period_ms ||
        cfg->io_timeout_ms > BB_MPU6050_MAX_I2C_TIMEOUT_MS) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->epoch.valid != 1U) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t period_ticks = 0U;
    uint32_t phase_ticks = 0U;
    if (!bb_sched_ms_to_ticks(cfg->period_ms, BB_MPU_ACQ_TICK_HZ, &period_ticks) ||
        period_ticks == 0U ||
        !bb_sched_ms_to_ticks(cfg->phase_offset_ms, BB_MPU_ACQ_TICK_HZ, &phase_ticks)) {
        return ESP_ERR_INVALID_ARG;
    }

    return ESP_OK;
}

#ifndef BB_IMU_HOST_TEST

static portMUX_TYPE s_mpu_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_mpu_starting = false;
static bool s_mpu_running  = false;
static TaskHandle_t s_mpu_task_handle = NULL;
static bb_imu_acq_task_config_t s_mpu_cfg;
static bb_imu_acq_stats_t s_mpu_stats;

static bool mpu_queue_send_nb(bb_queue_handle_t queue, const bb_sample_msg_t *msg)
{
    return xQueueSend((QueueHandle_t)queue, msg, 0) == pdTRUE;
}

static void mpu_acq_task(void *pvParameters)
{
    (void)pvParameters;
    bb_imu_acq_stats_t local_stats;
    memset(&local_stats, 0, sizeof(local_stats));

    uint32_t period_ticks = 0U;
    uint32_t phase_ticks = 0U;
    (void)bb_sched_ms_to_ticks(s_mpu_cfg.period_ms, BB_MPU_ACQ_TICK_HZ, &period_ticks);
    (void)bb_sched_ms_to_ticks(s_mpu_cfg.phase_offset_ms, BB_MPU_ACQ_TICK_HZ, &phase_ticks);

    uint32_t now_ticks = (uint32_t)xTaskGetTickCount();
    uint32_t first_wake = bb_sched_compute_first_wake(
        s_mpu_cfg.epoch.epoch_ticks, phase_ticks, period_ticks, now_ticks);
    TickType_t last_wake = (TickType_t)(first_wake - period_ticks);

    while (true) {
        uint32_t missed = 0U;
        uint32_t lw_u32 = (uint32_t)last_wake;
        if (bb_sched_advance_on_overrun(&lw_u32, period_ticks, (uint32_t)xTaskGetTickCount(), &missed)) {
            last_wake = (TickType_t)lw_u32;
            local_stats.missed_deadlines += missed;
        }

        if (xTaskDelayUntil(&last_wake, (TickType_t)period_ticks) == pdFALSE) {
            local_stats.missed_deadlines++;
            lw_u32 = (uint32_t)last_wake;
            if (bb_sched_advance_on_overrun(&lw_u32, period_ticks, (uint32_t)xTaskGetTickCount(), &missed)) {
                last_wake = (TickType_t)lw_u32;
                local_stats.missed_deadlines += missed;
            }
        }

        bb_mpu6050_acq_step(&s_mpu_cfg,
                            bb_mpu6050_read_sample,
                            mpu_queue_send_nb,
                            esp_timer_get_time,
                            &local_stats);

        local_stats.stack_hwm_bytes =
            (uint32_t)(uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t));

        portENTER_CRITICAL(&s_mpu_lock);
        s_mpu_stats = local_stats;
        portEXIT_CRITICAL(&s_mpu_lock);
    }
}

esp_err_t bb_mpu6050_acq_start(const bb_imu_acq_task_config_t *cfg)
{
    esp_err_t err = bb_mpu6050_acq_validate_config(cfg);
    if (err != ESP_OK) {
        return err;
    }
    if (!bb_mpu6050_is_initialized()) {
        return ESP_ERR_INVALID_STATE;
    }

    portENTER_CRITICAL(&s_mpu_lock);
    if (s_mpu_running || s_mpu_starting) {
        portEXIT_CRITICAL(&s_mpu_lock);
        return ESP_ERR_INVALID_STATE;
    }
    s_mpu_starting = true;
    s_mpu_cfg = *cfg;
    memset(&s_mpu_stats, 0, sizeof(s_mpu_stats));
    portEXIT_CRITICAL(&s_mpu_lock);

    err = bb_mpu6050_set_io_timeout_ms(cfg->io_timeout_ms);
    if (err != ESP_OK) {
        portENTER_CRITICAL(&s_mpu_lock);
        s_mpu_starting = false;
        portEXIT_CRITICAL(&s_mpu_lock);
        return err;
    }

    TaskHandle_t task_handle = NULL;
    BaseType_t rc = xTaskCreatePinnedToCore(
        mpu_acq_task,
        "mpu_acq",
        cfg->stack_bytes,
        NULL,
        cfg->priority,
        &task_handle,
        (BaseType_t)cfg->core_id);

    portENTER_CRITICAL(&s_mpu_lock);
    s_mpu_starting = false;
    if (rc != pdPASS) {
        s_mpu_running = false;
        s_mpu_task_handle = NULL;
        portEXIT_CRITICAL(&s_mpu_lock);
        ESP_LOGE(TAG, "Failed to create mpu_acq task");
        return ESP_ERR_NO_MEM;
    }
    s_mpu_task_handle = task_handle;
    s_mpu_running = true;
    portEXIT_CRITICAL(&s_mpu_lock);

    return ESP_OK;
}

bool bb_mpu6050_acq_is_running(void)
{
    bool running;
    portENTER_CRITICAL(&s_mpu_lock);
    running = s_mpu_running;
    portEXIT_CRITICAL(&s_mpu_lock);
    return running;
}

esp_err_t bb_mpu6050_acq_get_stats(bb_imu_acq_stats_t *out_stats)
{
    if (out_stats == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    portENTER_CRITICAL(&s_mpu_lock);
    *out_stats = s_mpu_stats;
    portEXIT_CRITICAL(&s_mpu_lock);
    return ESP_OK;
}

#else /* BB_IMU_HOST_TEST */

esp_err_t bb_mpu6050_acq_start(const bb_imu_acq_task_config_t *cfg)
{
    (void)cfg;
    return ESP_ERR_NOT_SUPPORTED;
}

bool bb_mpu6050_acq_is_running(void)
{
    return false;
}

esp_err_t bb_mpu6050_acq_get_stats(bb_imu_acq_stats_t *out_stats)
{
    if (out_stats == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    memset(out_stats, 0, sizeof(*out_stats));
    return ESP_OK;
}

#endif /* BB_IMU_HOST_TEST */
