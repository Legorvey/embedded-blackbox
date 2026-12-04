#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"

#include "board_config.h"
#include "bb_core_fsm.h"
#include "blackbox_contracts.h"
#include "blackbox_core.h"
#include "blackbox_imu_i2c.h"
#include "bb_mpu6050_acq.h"
#if BB_SPI_SENSOR_BACKEND == BB_SPI_BACKEND_BMI160
#include "bb_bmi160_spi.h"
#include "bb_bmi160_acq.h"
#else
#include "blackbox_imu_spi.h"
#endif
#include "blackbox_interface.h"
#include "blackbox_storage.h"
#include "blackbox_storage_writer.h"

static const char *TAG = "bb_main";

_Static_assert(BB_EVENT_CAPACITY <= BB_STORAGE_MAX_SAMPLES,
               "BB_EVENT_CAPACITY must not exceed BB_STORAGE_MAX_SAMPLES");
_Static_assert(BB_EVENT_CAPACITY <= BB_STORAGE_WRITER_STATIC_CAPACITY,
               "BB_EVENT_CAPACITY must not exceed BB_STORAGE_WRITER_STATIC_CAPACITY");

#define BB_STATUS_PUSH_PERIOD_US   500000LL    /* 500 ms (2 Hz) */
#define BB_DIAG_PERIOD_US          10000000LL  /* 10 s periodic telemetry */

/* Single-owner Core 1 static buffers (zero heap allocation in capture loop). */
static bb_core_t s_core;
static uint8_t s_history_mem[(BB_PRE_COUNT + 1U) * sizeof(bb_sample_t) + 1U];
static bb_sample_t s_event_buf[BB_EVENT_CAPACITY];
static bb_core_fsm_t s_core_fsm;

static QueueHandle_t s_q_samples = NULL;
static QueueHandle_t s_q_write_req = NULL;
static QueueHandle_t s_q_write_done = NULL;
static TaskHandle_t  s_core_task_handle = NULL;
static UBaseType_t   s_q_samples_hwm = 0U;

static bool s_mpu_ok = false;
static bool s_spi_imu_ok = false;
static bool s_sd_ok = false;
static bool s_writer_ok = false;
static uint32_t s_next_event_id = 1UL;

static uint8_t map_core_sensor_to_storage(bb_core_sensor_id_t sensor)
{
    if (sensor == BB_SENSOR_0) {
        return (uint8_t)BB_SENSOR_MPU6050_I2C;
    }
    if (sensor == BB_SENSOR_1) {
#if BB_SPI_SENSOR_BACKEND == BB_SPI_BACKEND_BMI160
        return (uint8_t)BB_SENSOR_BMI160_SPI;
#else
        return (uint8_t)BB_SENSOR_ADXL345_SPI;
#endif
    }
    return (uint8_t)BB_SENSOR_NONE;
}

static bb_sensor_health_t map_fsm_health(bb_core_fsm_health_t h)
{
    switch (h) {
    case BB_FSM_HEALTH_INIT_ONLY:
        return BB_SENSOR_HEALTH_INIT_ONLY;
    case BB_FSM_HEALTH_OK:
        return BB_SENSOR_HEALTH_OK;
    case BB_FSM_HEALTH_FAULT:
        return BB_SENSOR_HEALTH_FAULT;
    case BB_FSM_HEALTH_UNAVAILABLE:
    default:
        return BB_SENSOR_HEALTH_UNAVAILABLE;
    }
}

static bb_sys_state_t map_interface_state(const bb_status_t *st, const bb_core_fsm_t *fsm)
{
    bool any_imu = fsm->sensors[BB_SENSOR_0].initialized || fsm->sensors[BB_SENSOR_1].initialized;
    if (!s_sd_ok || !s_writer_ok || !any_imu) {
        return BB_STATE_FAULT;
    }
    if (st->state == BB_STATE_POST_CAPTURE ||
        st->state == BB_STATE_EVENT_READY ||
        st->state == BB_STATE_EVENT_LEASED) {
        return BB_STATE_RECORDING;
    }
    return BB_STATE_IDLE;
}

static void push_fault_interface_status(void)
{
    bb_interface_status_t ui_st = {
        .state = BB_STATE_FAULT,
        .imu_i2c_ok = false,
        .imu_spi_ok = false,
        .sd_ok = (s_writer_ok && bb_storage_get_status() == BB_STORAGE_STATUS_READY),
        .event_count = 0U,
        .ap_active = false,
        .connected_clients = 0U,
        .status_valid = true,
        .sensor_health_explicit = true,
        .imu_i2c_health = BB_SENSOR_HEALTH_UNAVAILABLE,
        .imu_spi_health = BB_SENSOR_HEALTH_UNAVAILABLE
    };
    bb_interface_update_status(&ui_st);
}

static void cleanup_queues_before_start(void)
{
    if (s_q_samples != NULL) {
        vQueueDelete(s_q_samples);
        s_q_samples = NULL;
    }
    if (s_q_write_req != NULL) {
        vQueueDelete(s_q_write_req);
        s_q_write_req = NULL;
    }
    if (s_q_write_done != NULL) {
        vQueueDelete(s_q_write_done);
        s_q_write_done = NULL;
    }
}

/* =========================================================================
 * Core FSM I/O Seam Callbacks
 * ========================================================================= */
static bool fsm_recv_sample(void *ctx, bb_sample_msg_t *out_msg, uint32_t wait_ms)
{
    (void)ctx;
    TickType_t ticks = (wait_ms > 0U) ? pdMS_TO_TICKS(wait_ms) : 0U;
    return xQueueReceive(s_q_samples, out_msg, ticks) == pdTRUE;
}

static bool fsm_recv_write_done(void *ctx, bb_write_done_t *out_done)
{
    (void)ctx;
    return xQueueReceive(s_q_write_done, out_done, 0) == pdTRUE;
}

static bool fsm_send_write_req(void *ctx, const bb_write_req_t *req)
{
    (void)ctx;
    return xQueueSend(s_q_write_req, req, 0) == pdTRUE;
}

static int64_t fsm_now_us(void *ctx)
{
    (void)ctx;
    return esp_timer_get_time();
}

static bool fsm_storage_is_ready(void *ctx)
{
    (void)ctx;
    return s_sd_ok && (bb_storage_get_status() == BB_STORAGE_STATUS_READY);
}

static void log_periodic_diagnostics(int64_t now_us,
                                     int64_t *io_last_diag_us,
                                     uint64_t *io_prev_mpu_ok,
                                     uint64_t *io_prev_bmi_ok)
{
    int64_t dt_us = now_us - *io_last_diag_us;
    if (dt_us < BB_DIAG_PERIOD_US) {
        return;
    }
    *io_last_diag_us = now_us;

    bb_imu_acq_stats_t mpu_st = {0};
    bb_imu_acq_stats_t bmi_st = {0};
    bb_storage_writer_stats_t wr_st = {0};
    bb_ui_oled_stats_t ui_st = {0};

    (void)bb_mpu6050_acq_get_stats(&mpu_st);
#if BB_SPI_SENSOR_BACKEND == BB_SPI_BACKEND_BMI160
    (void)bb_bmi160_acq_get_stats(&bmi_st);
#endif
    (void)bb_storage_writer_get_stats(&wr_st);
    (void)bb_interface_get_ui_stats(&ui_st);

    uint64_t d_mpu = (mpu_st.read_ok >= *io_prev_mpu_ok) ? (mpu_st.read_ok - *io_prev_mpu_ok) : 0ULL;
    uint64_t d_bmi = (bmi_st.read_ok >= *io_prev_bmi_ok) ? (bmi_st.read_ok - *io_prev_bmi_ok) : 0ULL;
    *io_prev_mpu_ok = mpu_st.read_ok;
    *io_prev_bmi_ok = bmi_st.read_ok;

    double dt_s = (dt_us > 0) ? ((double)dt_us / 1000000.0) : 1.0;
    double mpu_hz = (double)d_mpu / dt_s;
    double bmi_hz = (double)d_bmi / dt_s;

    bb_status_t core_st = bb_status(&s_core);
    bb_interface_status_t if_st = bb_interface_get_status();
    UBaseType_t q_occ = (s_q_samples != NULL) ? uxQueueMessagesWaiting(s_q_samples) : 0U;

    ESP_LOGI(TAG,
             "DIAG[%.1fs] MPU=%.1fHz(att=%llu,ok=%llu,err=%lu,drop=%lu,miss=%lu,max_us=%lu,hwm=%luB) "
             "BMI=%.1fHz(att=%llu,ok=%llu,err=%lu,drop=%lu,miss=%lu,max_us=%lu,hwm=%luB)",
             dt_s,
             mpu_hz, (unsigned long long)mpu_st.read_attempts, (unsigned long long)mpu_st.read_ok,
             (unsigned long)mpu_st.read_errors, (unsigned long)mpu_st.queue_drops,
             (unsigned long)mpu_st.missed_deadlines, (unsigned long)mpu_st.max_read_us,
             (unsigned long)mpu_st.stack_hwm_bytes,
             bmi_hz, (unsigned long long)bmi_st.read_attempts, (unsigned long long)bmi_st.read_ok,
             (unsigned long)bmi_st.read_errors, (unsigned long)bmi_st.queue_drops,
             (unsigned long)bmi_st.missed_deadlines, (unsigned long)bmi_st.max_read_us,
             (unsigned long)bmi_st.stack_hwm_bytes);

    ESP_LOGI(TAG,
             "DIAG_SYS q_samples=%u/%u(hwm=%u) core(deq=%llu,acc=%llu,rej=%llu,inv=%lu,stale=%lu,wdrop=%lu,"
             "trig=%llu,ok=%llu,fail=%llu,hwm=%luB) wr(req=%lu,ok=%lu,fail=%lu,last=%lums,max=%lums,hwm=%luB) "
             "oled(fr=%lu,err=%lu,max_us=%lu,hwm=%luB) heap(free=%lu,min=%lu) health(mpu=%d,bmi=%d,sd=%d,ap=%d)",
             (unsigned)q_occ, (unsigned)BB_SAMPLE_QUEUE_DEPTH, (unsigned)s_q_samples_hwm,
             (unsigned long long)s_core_fsm.stats.samples_dequeued,
             (unsigned long long)core_st.accepted_samples,
             (unsigned long long)core_st.rejected_samples,
             (unsigned long)s_core_fsm.stats.invalid_samples,
             (unsigned long)s_core_fsm.stats.stale_rejects,
             (unsigned long)s_core_fsm.stats.write_req_drops,
             (unsigned long long)core_st.qualified_triggers,
             (unsigned long long)core_st.completed_ok,
             (unsigned long long)core_st.completed_fail,
             (unsigned long)s_core_fsm.stats.stack_hwm_bytes,
             (unsigned long)wr_st.requests_processed,
             (unsigned long)wr_st.writes_ok,
             (unsigned long)wr_st.writes_failed,
             (unsigned long)wr_st.last_write_duration_ms,
             (unsigned long)wr_st.max_write_duration_ms,
             (unsigned long)wr_st.stack_hwm_bytes,
             (unsigned long)ui_st.frames_rendered,
             (unsigned long)ui_st.i2c_errors,
             (unsigned long)ui_st.max_flush_us,
             (unsigned long)ui_st.stack_hwm_bytes,
             (unsigned long)esp_get_free_heap_size(),
             (unsigned long)esp_get_minimum_free_heap_size(),
             (int)if_st.imu_i2c_health,
             (int)if_st.imu_spi_health,
             (int)if_st.sd_ok,
             (int)if_st.ap_active);
}

/* =========================================================================
 * Core 1: Single-Owner Core FSM Consumer Task (Prio 10, Stack 4096 B)
 * ========================================================================= */
static void core_fsm_task(void *pvParameters)
{
    (void)pvParameters;
    const bb_core_fsm_io_t io = {
        .recv_sample = fsm_recv_sample,
        .recv_write_done = fsm_recv_write_done,
        .send_write_req = fsm_send_write_req,
        .now_us = fsm_now_us,
        .storage_is_ready = fsm_storage_is_ready,
        .ctx = NULL
    };

    int64_t last_status_us = esp_timer_get_time();
    int64_t last_diag_us = last_status_us;
    uint64_t prev_mpu_ok = 0ULL;
    uint64_t prev_bmi_ok = 0ULL;

    while (true) {
        UBaseType_t occ = uxQueueMessagesWaiting(s_q_samples);
        if (occ > s_q_samples_hwm) {
            s_q_samples_hwm = occ;
        }

        bb_core_fsm_step(&s_core_fsm, &io);

        s_core_fsm.stats.stack_hwm_bytes =
            (uint32_t)(uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t));

        int64_t now_us = esp_timer_get_time();
        if (now_us >= 0 && (now_us - last_status_us) >= BB_STATUS_PUSH_PERIOD_US) {
            last_status_us = now_us;
            bb_status_t st = bb_status(&s_core);
            bb_sensor_health_t mpu_h = map_fsm_health(
                bb_core_fsm_get_sensor_health(&s_core_fsm, BB_SENSOR_0, (uint64_t)now_us));
            bb_sensor_health_t spi_h = map_fsm_health(
                bb_core_fsm_get_sensor_health(&s_core_fsm, BB_SENSOR_1, (uint64_t)now_us));

            bb_interface_status_t ui_st = {
                .state = map_interface_state(&st, &s_core_fsm),
                .imu_i2c_ok = (mpu_h == BB_SENSOR_HEALTH_OK),
                .imu_spi_ok = (spi_h == BB_SENSOR_HEALTH_OK),
                .sd_ok = (s_sd_ok && s_writer_ok && bb_storage_get_status() == BB_STORAGE_STATUS_READY),
                .event_count = (uint32_t)st.completed_ok,
                .ap_active = false,
                .connected_clients = 0U,
                .status_valid = true,
                .sensor_health_explicit = true,
                .imu_i2c_health = mpu_h,
                .imu_spi_health = spi_h
            };
            bb_interface_update_status(&ui_st);
        }

        if (now_us >= 0) {
            log_periodic_diagnostics(now_us, &last_diag_us, &prev_mpu_ok, &prev_bmi_ok);
        }
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 Motion Event Black Box starting (5-owner architecture)...");

    /* 1. Bring up SoftAP + HTTP + optional OLED UI first so DEGRADED telemetry is reachable. */
    bb_interface_set_led_gpio(BB_LED_PIN);
    bb_interface_config_t if_cfg = BB_INTERFACE_CONFIG_DEFAULT();
    if_cfg.ui_task.core_id        = BB_UI_TASK_CORE;
    if_cfg.ui_task.priority       = BB_UI_TASK_PRIO;
    if_cfg.ui_task.stack_bytes    = BB_UI_TASK_STACK;
    if_cfg.ui_task.period_ms      = BB_UI_PERIOD_MS;
    if_cfg.ui_task.i2c_timeout_ms = BB_OLED_I2C_TIMEOUT_MS;
    if_cfg.ui_task.enabled        = false;
    if_cfg.httpd_core_id          = BB_HTTPD_TASK_CORE;
    if_cfg.httpd_priority         = BB_HTTPD_TASK_PRIO;
    if_cfg.httpd_stack_bytes      = BB_HTTPD_TASK_STACK;
#if BB_ENABLE_OLED
    if (BB_OLED_PIN_SDA != GPIO_NUM_NC && BB_OLED_PIN_SCL != GPIO_NUM_NC) {
        if_cfg.oled.enabled        = true;
        if_cfg.oled.manage_i2c_bus = true;
        if_cfg.oled.i2c_port       = BB_OLED_I2C_PORT;
        if_cfg.oled.sda_io_num     = BB_OLED_PIN_SDA;
        if_cfg.oled.scl_io_num     = BB_OLED_PIN_SCL;
        if_cfg.oled.i2c_addr       = BB_OLED_I2C_ADDR;
        if_cfg.oled.height         = (bb_oled_height_t)BB_OLED_HEIGHT;
        if_cfg.oled.i2c_timeout_ms = BB_OLED_I2C_TIMEOUT_MS;
        if_cfg.ui_task.enabled     = true;
    }
#endif
    esp_err_t err = bb_interface_init_with_config(&if_cfg);
    if (err == ESP_OK) {
        err = bb_interface_start();
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Interface startup failed (%s)", esp_err_to_name(err));
    }

    /* 2. Mount microSD (SPI2_HOST) if physical pins are configured. */
    if (BB_SD_PIN_CS == GPIO_NUM_NC) {
        ESP_LOGW(TAG, "SD pins TBD (GPIO_NUM_NC) — running in DEGRADED (no storage) mode");
    } else {
        bb_storage_config_t sd_cfg = BB_STORAGE_CONFIG_DEFAULT();
        sd_cfg.host_id        = BB_SD_SPI_HOST;
        sd_cfg.gpio_mosi      = BB_SD_PIN_MOSI;
        sd_cfg.gpio_miso      = BB_SD_PIN_MISO;
        sd_cfg.gpio_sclk      = BB_SD_PIN_SCLK;
        sd_cfg.gpio_cs        = BB_SD_PIN_CS;
        sd_cfg.max_open_files = BB_SD_MAX_OPEN_FILES;
        sd_cfg.max_freq_khz   = BB_SD_MAX_FREQ_KHZ;

        if (bb_storage_init(&sd_cfg) == ESP_OK && bb_storage_self_test() == ESP_OK) {
            uint32_t max_id = 0UL;
            s_sd_ok = true;
            if (bb_storage_get_event_id_state(&max_id, &s_next_event_id) != ESP_OK) {
                s_next_event_id = 1UL;
            }
            ESP_LOGI(TAG, "microSD ready; max_event_id=%lu, next_event_id=%lu",
                     (unsigned long)max_id, (unsigned long)s_next_event_id);
        } else {
            ESP_LOGE(TAG, "microSD init/self-test failed (status=%s)",
                     bb_storage_status_to_str(bb_storage_get_status()));
        }
    }

    /* 3. Init MPU6050 (I2C_NUM_0) if physical pins are configured. */
    if (BB_MPU_PIN_SDA != GPIO_NUM_NC && BB_MPU_PIN_SCL != GPIO_NUM_NC) {
        bb_mpu6050_config_t mpu_cfg = BB_MPU6050_CONFIG_DEFAULT();
        mpu_cfg.i2c_port      = BB_MPU_I2C_PORT;
        mpu_cfg.sda_io_num    = BB_MPU_PIN_SDA;
        mpu_cfg.scl_io_num    = BB_MPU_PIN_SCL;
        mpu_cfg.dev_addr      = BB_MPU_I2C_ADDR;
        mpu_cfg.scl_speed_hz  = BB_MPU_SCL_HZ;
        mpu_cfg.io_timeout_ms = BB_MPU_IO_TIMEOUT_MS;

        if (bb_mpu6050_init(&mpu_cfg) == ESP_OK && bb_mpu6050_self_test() == ESP_OK) {
            s_mpu_ok = true;
        } else {
            ESP_LOGE(TAG, "MPU6050 init/self-test failed");
        }
    } else {
        ESP_LOGW(TAG, "MPU6050 pins TBD (GPIO_NUM_NC)");
    }

    /* 4. Init SPI IMU (SPI3_HOST) if physical pins are configured. */
#if BB_SPI_SENSOR_BACKEND == BB_SPI_BACKEND_BMI160
    if (BB_BMI160_PIN_CS != GPIO_NUM_NC) {
        bb_bmi160_config_t bmi_cfg = BB_BMI160_CONFIG_DEFAULT();
        bmi_cfg.host_id        = BB_BMI160_SPI_HOST;
        bmi_cfg.mosi_io_num    = BB_BMI160_PIN_MOSI;
        bmi_cfg.miso_io_num    = BB_BMI160_PIN_MISO;
        bmi_cfg.sclk_io_num    = BB_BMI160_PIN_SCLK;
        bmi_cfg.cs_io_num      = BB_BMI160_PIN_CS;
        bmi_cfg.clock_speed_hz = BB_BMI160_CLK_HZ;

        if (bb_bmi160_init(&bmi_cfg) == ESP_OK && bb_bmi160_self_test() == ESP_OK) {
            s_spi_imu_ok = true;
        } else {
            ESP_LOGE(TAG, "BMI160 init/self-test failed");
        }
    } else {
        ESP_LOGW(TAG, "BMI160 pins TBD (GPIO_NUM_NC)");
    }
#else
    if (BB_ADXL_PIN_CS != GPIO_NUM_NC) {
        bb_adxl345_config_t adxl_cfg = BB_ADXL345_CONFIG_DEFAULT();
        adxl_cfg.host_id        = BB_ADXL_SPI_HOST;
        adxl_cfg.mosi_io_num    = BB_ADXL_PIN_MOSI;
        adxl_cfg.miso_io_num    = BB_ADXL_PIN_MISO;
        adxl_cfg.sclk_io_num    = BB_ADXL_PIN_SCLK;
        adxl_cfg.cs_io_num      = BB_ADXL_PIN_CS;
        adxl_cfg.clock_speed_hz = BB_ADXL_CLK_HZ;

        if (bb_adxl345_init(&adxl_cfg) == ESP_OK && bb_adxl345_self_test() == ESP_OK) {
            s_spi_imu_ok = true;
        } else {
            ESP_LOGE(TAG, "ADXL345 init/self-test failed");
        }
    } else {
        ESP_LOGW(TAG, "ADXL345 pins TBD (GPIO_NUM_NC)");
    }
#endif

    /* 5. Select boot-time trigger source (MPU preferred, SPI IMU fallback) and init Core. */
    bb_core_sensor_id_t trig_sensor = BB_SENSOR_0;
    uint32_t trig_flag = (uint32_t)BB_EVENT_FLAG_TRIG_I2C;
    bool trig_fallback = false;
    bb_core_fsm_select_trigger(s_mpu_ok, s_spi_imu_ok, true, &trig_sensor, &trig_flag, &trig_fallback);
    if (trig_fallback) {
        ESP_LOGW(TAG, "MPU6050 unavailable — boot-time trigger fallback to BB_SENSOR_1 (flags=0x%lx)",
                 (unsigned long)trig_flag);
    }

    bb_config_t core_cfg = {
        .trigger_sensor = trig_sensor,
        .high_mg        = BB_TRIG_HIGH_MG,
        .low_mg         = BB_TRIG_LOW_MG,
        .streak         = BB_TRIG_STREAK,
        .pre_count      = BB_PRE_COUNT,
        .post_count     = BB_POST_COUNT,
        .max_post_us    = BB_MAX_POST_US
    };
    if (bb_core_init(&s_core, &core_cfg, s_history_mem, (uint32_t)sizeof(s_history_mem),
                     s_event_buf, BB_EVENT_CAPACITY) != BB_OK) {
        ESP_LOGE(TAG, "bb_core_init failed — halting task startup");
        push_fault_interface_status();
        return;
    }

    /* 6. Create FreeRTOS IPC queues before starting any dependent tasks. */
    s_q_samples    = xQueueCreate(BB_SAMPLE_QUEUE_DEPTH, sizeof(bb_sample_msg_t));
    s_q_write_req  = xQueueCreate(BB_WRITE_REQ_QUEUE_DEPTH, sizeof(bb_write_req_t));
    s_q_write_done = xQueueCreate(BB_WRITE_DONE_QUEUE_DEPTH, sizeof(bb_write_done_t));
    if (s_q_samples == NULL || s_q_write_req == NULL || s_q_write_done == NULL) {
        ESP_LOGE(TAG, "Queue creation failed — cleaning up");
        cleanup_queues_before_start();
        push_fault_interface_status();
        return;
    }

    /* 7. Start component-owned Storage writer task (Core 0, Prio 6, Stack 8192 B). */
    bb_storage_writer_config_t writer_cfg = {
        .req_queue             = (bb_queue_handle_t)s_q_write_req,
        .done_queue            = (bb_queue_handle_t)s_q_write_done,
        .core_id               = BB_WRITER_TASK_CORE,
        .priority              = BB_WRITER_TASK_PRIO,
        .stack_bytes           = BB_WRITER_TASK_STACK,
        .max_samples_per_event = BB_EVENT_CAPACITY
    };
    esp_err_t writer_err = bb_storage_writer_start(&writer_cfg);
    if (writer_err == ESP_OK) {
        s_writer_ok = true;
    } else {
        s_writer_ok = false;
        ESP_LOGE(TAG, "Storage writer startup failed (%s) — running without SD persistence",
                 esp_err_to_name(writer_err));
    }

    /* 8. Initialize Core FSM and start core_fsm_task BEFORE releasing producers. */
    bb_core_fsm_task_config_t fsm_cfg = {
        .sample_queue           = (bb_queue_handle_t)s_q_samples,
        .write_req_queue        = (bb_queue_handle_t)s_q_write_req,
        .write_done_queue       = (bb_queue_handle_t)s_q_write_done,
        .core_id                = BB_CORE_TASK_CORE,
        .priority               = BB_CORE_TASK_PRIO,
        .stack_bytes            = BB_CORE_TASK_STACK,
        .tick_wait_ms           = BB_CORE_TICK_WAIT_MS,
        .status_push_period_ms  = (uint32_t)(BB_STATUS_PUSH_PERIOD_US / 1000LL),
        .sample_rate_hz         = BB_SAMPLE_RATE_HZ,
        .sensor0_storage_id     = map_core_sensor_to_storage(BB_SENSOR_0),
        .sensor1_storage_id     = map_core_sensor_to_storage(BB_SENSOR_1),
        .allow_trigger_fallback = true
    };
    if (bb_core_fsm_init(&s_core_fsm, &s_core, &fsm_cfg,
                         s_mpu_ok, s_spi_imu_ok, s_writer_ok, s_next_event_id) != BB_OK) {
        ESP_LOGE(TAG, "bb_core_fsm_init failed — halting task startup");
        if (!s_writer_ok) {
            cleanup_queues_before_start();
        }
        push_fault_interface_status();
        return;
    }

    BaseType_t ok_c = xTaskCreatePinnedToCore(
        core_fsm_task, "core_fsm",
        BB_CORE_TASK_STACK, NULL, BB_CORE_TASK_PRIO, &s_core_task_handle, BB_CORE_TASK_CORE);
    if (ok_c != pdPASS) {
        ESP_LOGE(TAG, "FreeRTOS core_fsm task creation failed — halting producers");
        s_core_task_handle = NULL;
        if (!s_writer_ok) {
            cleanup_queues_before_start();
        }
        push_fault_interface_status();
        return;
    }

    /* 9. Capture common scheduling epoch and start IMU producer tasks on Core 1. */
    int64_t epoch_now_us = esp_timer_get_time();
    bb_sched_epoch_t epoch = {
        .epoch_ticks = (uint32_t)xTaskGetTickCount(),
        .epoch_us    = (epoch_now_us >= 0) ? (uint64_t)epoch_now_us : 0ULL,
        .valid       = 1U
    };

    bool bmi_task_ok = false;
#if BB_SPI_SENSOR_BACKEND == BB_SPI_BACKEND_BMI160
    if (s_spi_imu_ok) {
        bb_imu_acq_task_config_t bmi_task_cfg = {
            .sample_queue      = (bb_queue_handle_t)s_q_samples,
            .core_sensor       = BB_SENSOR_1,
            .storage_sensor_id = (uint8_t)BB_SENSOR_BMI160_SPI,
            .core_id           = BB_BMI_TASK_CORE,
            .priority          = BB_BMI_TASK_PRIO,
            .stack_bytes       = BB_BMI_TASK_STACK,
            .period_ms         = BB_BMI_PERIOD_MS,
            .phase_offset_ms   = BB_BMI_PHASE_OFFSET_MS,
            .io_timeout_ms     = BB_BMI_IO_TIMEOUT_MS,
            .epoch             = epoch
        };
        if (bb_bmi160_acq_start(&bmi_task_cfg) == ESP_OK) {
            bmi_task_ok = true;
        } else {
            ESP_LOGE(TAG, "bb_bmi160_acq_start failed");
            bb_core_fsm_set_sensor_initialized(&s_core_fsm, BB_SENSOR_1, false);
        }
    }
#endif

    bool mpu_task_ok = false;
    if (s_mpu_ok) {
        bb_imu_acq_task_config_t mpu_task_cfg = {
            .sample_queue      = (bb_queue_handle_t)s_q_samples,
            .core_sensor       = BB_SENSOR_0,
            .storage_sensor_id = (uint8_t)BB_SENSOR_MPU6050_I2C,
            .core_id           = BB_MPU_TASK_CORE,
            .priority          = BB_MPU_TASK_PRIO,
            .stack_bytes       = BB_MPU_TASK_STACK,
            .period_ms         = BB_MPU_PERIOD_MS,
            .phase_offset_ms   = BB_MPU_PHASE_OFFSET_MS,
            .io_timeout_ms     = BB_MPU_IO_TIMEOUT_MS,
            .epoch             = epoch
        };
        if (bb_mpu6050_acq_start(&mpu_task_cfg) == ESP_OK) {
            mpu_task_ok = true;
        } else {
            ESP_LOGE(TAG, "bb_mpu6050_acq_start failed");
            bb_core_fsm_set_sensor_initialized(&s_core_fsm, BB_SENSOR_0, false);
        }
    }

    ESP_LOGI(TAG,
             "5-owner tasks started (core_fsm=1, mpu_acq=%d, bmi_acq=%d, writer=%d, trig=S%d/0x%lx, sd=%d)",
             (int)mpu_task_ok, (int)bmi_task_ok, (int)s_writer_ok,
             (int)s_core_fsm.active_trigger_sensor,
             (unsigned long)s_core_fsm.active_trigger_flag,
             (int)s_sd_ok);
}
