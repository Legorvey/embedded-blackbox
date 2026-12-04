#include "blackbox_storage_writer.h"
#include "bb_storage_internal.h"

#include <string.h>

#ifndef BB_STORAGE_HOST_TEST
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "bb_storage_writer";
#endif

_Static_assert(BB_STORAGE_WRITER_STATIC_CAPACITY >= 1U &&
                   BB_STORAGE_WRITER_STATIC_CAPACITY <= BB_STORAGE_MAX_SAMPLES,
               "BB_STORAGE_WRITER_STATIC_CAPACITY must be within 1..BB_STORAGE_MAX_SAMPLES");

esp_err_t bb_storage_writer_convert_request(const bb_write_req_t *req,
                                            bb_storage_sample_t *scratch_buf,
                                            size_t scratch_cap,
                                            bb_event_record_t *out_record)
{
    uint8_t s0_id;
    uint8_t s1_id;
    size_t post_samples = 0U;

    if (req == NULL || scratch_buf == NULL || out_record == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (scratch_cap == 0U || scratch_cap > BB_STORAGE_MAX_SAMPLES) {
        return ESP_ERR_INVALID_ARG;
    }
    if (req->job.samples == NULL || req->job.count == 0U || req->job.pre_count > req->job.count) {
        return ESP_ERR_INVALID_ARG;
    }
    if ((size_t)req->job.count > scratch_cap) {
        return ESP_ERR_INVALID_SIZE;
    }

    s0_id = (req->sensor0_storage_id != 0U)
        ? req->sensor0_storage_id
        : (uint8_t)BB_SENSOR_MPU6050_I2C;
    s1_id = (req->sensor1_storage_id != 0U)
        ? req->sensor1_storage_id
        : (uint8_t)BB_SENSOR_BMI160_SPI;

    for (uint32_t i = 0U; i < req->job.count; i++) {
        const bb_sample_t *src = &req->job.samples[i];
        bb_storage_sample_t *dst = &scratch_buf[i];
        int64_t diff_us = (int64_t)src->timestamp_us - (int64_t)req->job.trigger_timestamp_us;

        dst->timestamp_us = src->timestamp_us;
        dst->offset_ms    = (int32_t)(diff_us / 1000LL);
        if (src->sensor == BB_SENSOR_0) {
            dst->sensor_id = s0_id;
        } else if (src->sensor == BB_SENSOR_1) {
            dst->sensor_id = s1_id;
        } else {
            dst->sensor_id = (uint8_t)BB_SENSOR_NONE;
        }
        dst->accel_x_mg  = src->accel_mg[0];
        dst->accel_y_mg  = src->accel_mg[1];
        dst->accel_z_mg  = src->accel_mg[2];
        if (src->gyro_valid != 0U) {
            dst->gyro_x_mdps = src->gyro_mdps[0];
            dst->gyro_y_mdps = src->gyro_mdps[1];
            dst->gyro_z_mdps = src->gyro_mdps[2];
        } else {
            dst->gyro_x_mdps = 0;
            dst->gyro_y_mdps = 0;
            dst->gyro_z_mdps = 0;
        }
    }

    if (req->job.count > (req->job.pre_count + 1U)) {
        post_samples = (size_t)(req->job.count - req->job.pre_count - 1U);
    }

    out_record->format_version       = BB_STORAGE_FORMAT_VERSION;
    out_record->sample_rate_hz       = req->sample_rate_hz;
    out_record->event_id             = req->event_id;
    out_record->trigger_timestamp_us = req->job.trigger_timestamp_us;
    out_record->flags                = req->event_flags;
    out_record->pre_event_samples    = (size_t)req->job.pre_count;
    out_record->post_event_samples   = post_samples;
    out_record->sample_count         = (size_t)req->job.count;
    out_record->samples              = scratch_buf;

    return ESP_OK;
}

esp_err_t bb_storage_writer_process_request(const bb_write_req_t *req,
                                            bb_storage_sample_t *scratch_buf,
                                            size_t scratch_cap,
                                            bb_write_done_t *out_done,
                                            char *out_final_path,
                                            size_t final_path_sz)
{
    bb_event_record_t record;
    esp_err_t err;
    uint32_t duration_ms = 0U;

    if (req == NULL || out_done == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    out_done->token             = req->job.token;
    out_done->result            = BB_COMPLETE_FAIL;
    out_done->storage_err       = (int32_t)ESP_ERR_INVALID_ARG;
    out_done->write_duration_ms = 0U;

    if (out_final_path != NULL && final_path_sz > 0U) {
        out_final_path[0] = '\0';
    }

    err = bb_storage_writer_convert_request(req, scratch_buf, scratch_cap, &record);
    if (err != ESP_OK) {
        out_done->storage_err = (int32_t)err;
        return err;
    }

    err = bb_storage_write_event_timed(&record, out_final_path, final_path_sz, &duration_ms);
    out_done->storage_err       = (int32_t)err;
    out_done->write_duration_ms = duration_ms;
    out_done->result            = (err == ESP_OK) ? BB_COMPLETE_OK : BB_COMPLETE_FAIL;

    return err;
}

#ifndef BB_STORAGE_HOST_TEST

/* Static staging buffer kept outside the 8192 B writer task stack (801 * 40 B = 32,040 B). */
static bb_storage_sample_t s_writer_samples[BB_STORAGE_WRITER_STATIC_CAPACITY];

static portMUX_TYPE s_writer_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_writer_starting = false;
static bool s_writer_running  = false;
static TaskHandle_t s_writer_task_handle = NULL;
static bb_storage_writer_config_t s_writer_cfg;
static bb_storage_writer_stats_t  s_writer_stats;

static void storage_writer_task(void *pvParameters)
{
    (void)pvParameters;
    bb_write_req_t req;
    char final_path[BB_STORAGE_MAX_PATH_LEN];

    while (true) {
        if (xQueueReceive((QueueHandle_t)s_writer_cfg.req_queue, &req, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        bb_write_done_t done;
        esp_err_t err = bb_storage_writer_process_request(
            &req,
            s_writer_samples,
            (size_t)s_writer_cfg.max_samples_per_event,
            &done,
            final_path,
            sizeof(final_path));

        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Saved event %lu -> %s (%lu samples, %lu ms)",
                     (unsigned long)req.event_id,
                     final_path,
                     (unsigned long)req.job.count,
                     (unsigned long)done.write_duration_ms);
        } else {
            ESP_LOGE(TAG, "Failed to save event %lu (%s, %lu ms)",
                     (unsigned long)req.event_id,
                     esp_err_to_name(err),
                     (unsigned long)done.write_duration_ms);
        }

        uint32_t hwm_bytes = (uint32_t)(uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t));
        portENTER_CRITICAL(&s_writer_lock);
        s_writer_stats.requests_processed++;
        if (done.result == BB_COMPLETE_OK) {
            s_writer_stats.writes_ok++;
        } else {
            s_writer_stats.writes_failed++;
        }
        s_writer_stats.last_write_duration_ms = done.write_duration_ms;
        if (done.write_duration_ms > s_writer_stats.max_write_duration_ms) {
            s_writer_stats.max_write_duration_ms = done.write_duration_ms;
        }
        s_writer_stats.stack_hwm_bytes = hwm_bytes;
        portEXIT_CRITICAL(&s_writer_lock);

        /* Never silently discard a completion token; block until q_write_done accepts it. */
        while (xQueueSend((QueueHandle_t)s_writer_cfg.done_queue, &done, portMAX_DELAY) != pdTRUE) {
        }
    }
}

esp_err_t bb_storage_writer_start(const bb_storage_writer_config_t *cfg)
{
    TaskHandle_t task_handle = NULL;
    BaseType_t rc;

    if (cfg == NULL || cfg->req_queue == NULL || cfg->done_queue == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->core_id != 0 && cfg->core_id != 1 && cfg->core_id != tskNO_AFFINITY) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->priority == 0U || cfg->priority >= configMAX_PRIORITIES) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->stack_bytes < 4096U) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->max_samples_per_event == 0U ||
        cfg->max_samples_per_event > BB_STORAGE_WRITER_STATIC_CAPACITY) {
        return ESP_ERR_INVALID_ARG;
    }

    portENTER_CRITICAL(&s_writer_lock);
    if (s_writer_running || s_writer_starting) {
        portEXIT_CRITICAL(&s_writer_lock);
        return ESP_ERR_INVALID_STATE;
    }
    s_writer_starting = true;
    s_writer_cfg = *cfg;
    memset(&s_writer_stats, 0, sizeof(s_writer_stats));
    portEXIT_CRITICAL(&s_writer_lock);

    rc = xTaskCreatePinnedToCore(
        storage_writer_task,
        "storage_writer",
        cfg->stack_bytes,
        NULL,
        cfg->priority,
        &task_handle,
        (BaseType_t)cfg->core_id);

    portENTER_CRITICAL(&s_writer_lock);
    s_writer_starting = false;
    if (rc != pdPASS) {
        s_writer_running = false;
        s_writer_task_handle = NULL;
        portEXIT_CRITICAL(&s_writer_lock);
        return ESP_ERR_NO_MEM;
    }
    s_writer_task_handle = task_handle;
    s_writer_running = true;
    portEXIT_CRITICAL(&s_writer_lock);

    return ESP_OK;
}

bool bb_storage_writer_is_running(void)
{
    bool running;

    portENTER_CRITICAL(&s_writer_lock);
    running = s_writer_running;
    portEXIT_CRITICAL(&s_writer_lock);

    return running;
}

esp_err_t bb_storage_writer_get_stats(bb_storage_writer_stats_t *out_stats)
{
    if (out_stats == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    portENTER_CRITICAL(&s_writer_lock);
    *out_stats = s_writer_stats;
    portEXIT_CRITICAL(&s_writer_lock);

    return ESP_OK;
}

#else /* BB_STORAGE_HOST_TEST */

esp_err_t bb_storage_writer_start(const bb_storage_writer_config_t *cfg)
{
    (void)cfg;
    return ESP_ERR_NOT_SUPPORTED;
}

bool bb_storage_writer_is_running(void)
{
    return false;
}

esp_err_t bb_storage_writer_get_stats(bb_storage_writer_stats_t *out_stats)
{
    if (out_stats == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    memset(out_stats, 0, sizeof(*out_stats));
    return ESP_OK;
}

#endif /* BB_STORAGE_HOST_TEST */
