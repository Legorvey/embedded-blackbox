#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "board_config.h"
#include "blackbox_contracts.h"
#include "blackbox_core.h"
#include "blackbox_imu_i2c.h"
#if BB_SPI_SENSOR_BACKEND == BB_SPI_BACKEND_BMI160
#include "bb_bmi160_spi.h"
#else
#include "blackbox_imu_spi.h"
#endif
#include "blackbox_interface.h"
#include "blackbox_storage.h"
#include "blackbox_storage_writer.h"

static const char *TAG = "bb_main";

_Static_assert(BB_EVENT_CAPACITY <= BB_STORAGE_MAX_SAMPLES,
               "BB_EVENT_CAPACITY must not exceed BB_STORAGE_MAX_SAMPLES");

#define BB_BOOT_SCAN_MAX_FILES  128U
#define BB_STATUS_PUSH_TICKS    50U  /* 50 * 10 ms = 500 ms (2 Hz) */

/* Single-owner Core 1 static buffers (zero heap allocation in capture loop). */
static bb_core_t s_core;
static uint8_t s_history_mem[(BB_PRE_COUNT + 1U) * sizeof(bb_sample_t) + 1U];
static bb_sample_t s_event_buf[BB_EVENT_CAPACITY];

/* Static boot-scan filename buffer. */
static char s_boot_scan_files[BB_BOOT_SCAN_MAX_FILES][BB_STORAGE_MAX_FILENAME_LEN];

static QueueHandle_t s_q_write_req = NULL;
static QueueHandle_t s_q_write_done = NULL;

static bool s_mpu_ok = false;
static bool s_spi_imu_ok = false;
static bool s_mpu_recent_ok = false;
static bool s_spi_imu_recent_ok = false;
static bool s_mpu_read_err = false;
static bool s_spi_imu_read_err = false;
static bool s_sd_ok = false;
static bool s_writer_ok = false;
static uint32_t s_next_event_id = 1UL;

static bb_sensor_health_t sensor_health_from_flags(bool inited, bool recent_ok, bool read_err)
{
    if (!inited) {
        return BB_SENSOR_HEALTH_UNAVAILABLE;
    }
    if (read_err) {
        return BB_SENSOR_HEALTH_FAULT;
    }
    return recent_ok ? BB_SENSOR_HEALTH_OK : BB_SENSOR_HEALTH_INIT_ONLY;
}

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

static uint32_t discover_next_event_id(void)
{
    size_t count = 0U;
    uint32_t max_id = 0UL;

    if (bb_storage_list_completed_events(s_boot_scan_files, BB_BOOT_SCAN_MAX_FILES, &count) != ESP_OK) {
        return 1UL;
    }

    for (size_t i = 0U; i < count; i++) {
        /* Validated 8.3 name: "E<7-HEX>.CSV" */
        unsigned long parsed = strtoul(&s_boot_scan_files[i][1], NULL, 16);
        if (parsed <= BB_STORAGE_MAX_EVENT_ID && (uint32_t)parsed > max_id) {
            max_id = (uint32_t)parsed;
        }
    }

    if (max_id >= BB_STORAGE_MAX_EVENT_ID) {
        return 0UL; /* Exhausted */
    }
    return max_id + 1UL;
}

static bb_sys_state_t map_interface_state(const bb_status_t *st)
{
    if (!s_sd_ok || !s_writer_ok || (!s_mpu_ok && !s_spi_imu_ok)) {
        return BB_STATE_FAULT;
    }
    if (st->state == BB_STATE_POST_CAPTURE ||
        st->state == BB_STATE_EVENT_READY ||
        st->state == BB_STATE_EVENT_LEASED) {
        return BB_STATE_RECORDING;
    }
    return BB_STATE_IDLE;
}

/* =========================================================================
 * Core 1: 100 Hz Real-Time Sensor Capture & blackbox_core Owner Task
 * ========================================================================= */
static void capture_core_task(void *pvParameters)
{
    (void)pvParameters;
    TickType_t last_wake = xTaskGetTickCount();
    uint32_t tick_counter = 0U;

    while (true) {
        xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(BB_CAPTURE_PERIOD_MS));

        /* 1. Process storage completion reply (non-blocking) to unlock event_buf. */
        bb_write_done_t done;
        if (xQueueReceive(s_q_write_done, &done, 0) == pdTRUE) {
            (void)bb_complete(&s_core, done.token, done.result);
        }

        /* 2. Read MPU6050 (I2C_NUM_0) -> BB_SENSOR_0 */
        if (s_mpu_ok) {
            bb_mpu6050_sample_t mpu;
            if (bb_mpu6050_read_sample(&mpu) == ESP_OK && mpu.timestamp_us >= 0) {
                s_mpu_recent_ok = true;
                s_mpu_read_err = false;
                bb_sample_t s0 = {
                    .sensor = BB_SENSOR_0,
                    .valid = 1U,
                    .timestamp_us = (uint64_t)mpu.timestamp_us,
                    .accel_mg = { mpu.accel_x_mg, mpu.accel_y_mg, mpu.accel_z_mg }
                };
                (void)bb_ingest(&s_core, &s0);
            } else {
                s_mpu_read_err = true;
            }
        }

        /* 3. Read SPI IMU (SPI3_HOST) -> BB_SENSOR_1 */
        if (s_spi_imu_ok) {
#if BB_SPI_SENSOR_BACKEND == BB_SPI_BACKEND_BMI160
            bb_bmi160_sample_t bmi;
            if (bb_bmi160_read_sample(&bmi) == ESP_OK && bmi.timestamp_us >= 0) {
                s_spi_imu_recent_ok = true;
                s_spi_imu_read_err = false;
                bb_sample_t s1 = {
                    .sensor = BB_SENSOR_1,
                    .valid = 1U,
                    .timestamp_us = (uint64_t)bmi.timestamp_us,
                    .accel_mg = { bmi.accel_x_mg, bmi.accel_y_mg, bmi.accel_z_mg }
                };
                (void)bb_ingest(&s_core, &s1);
            } else {
                s_spi_imu_read_err = true;
            }
#else
            bb_adxl345_sample_t adxl;
            if (bb_adxl345_read_sample(&adxl) == ESP_OK && adxl.timestamp_us >= 0) {
                s_spi_imu_recent_ok = true;
                s_spi_imu_read_err = false;
                bb_sample_t s1 = {
                    .sensor = BB_SENSOR_1,
                    .valid = 1U,
                    .timestamp_us = (uint64_t)adxl.timestamp_us,
                    .accel_mg = { adxl.accel_x_mg, adxl.accel_y_mg, adxl.accel_z_mg }
                };
                (void)bb_ingest(&s_core, &s1);
            } else {
                s_spi_imu_read_err = true;
            }
#endif
        }

        /* 4. Advance core monotonic clock (expires finite post-capture timeout). */
        int64_t now_us = esp_timer_get_time();
        if (now_us >= 0) {
            (void)bb_tick(&s_core, (uint64_t)now_us);
        }

        /* 5. Non-blocking handoff when a frozen event is ready. */
        bb_job_t job;
        if (bb_take_event(&s_core, &job) == BB_OK) {
            if (s_sd_ok && s_writer_ok && s_next_event_id >= 1UL && s_next_event_id <= BB_STORAGE_MAX_EVENT_ID) {
                bb_write_req_t req = {
                    .job = job,
                    .event_id = s_next_event_id,
                    .event_flags = (uint32_t)BB_EVENT_FLAG_TRIG_I2C,
                    .sample_rate_hz = BB_SAMPLE_RATE_HZ,
                    .sensor0_storage_id = (uint8_t)BB_SENSOR_MPU6050_I2C,
                    .sensor1_storage_id = map_core_sensor_to_storage(BB_SENSOR_1)
                };
                if (xQueueSend(s_q_write_req, &req, 0) == pdTRUE) {
                    s_next_event_id++;
                } else {
                    (void)bb_complete(&s_core, job.token, BB_COMPLETE_FAIL);
                }
            } else {
                /* Storage/writer unavailable or event_id exhausted: release lease immediately. */
                (void)bb_complete(&s_core, job.token, BB_COMPLETE_FAIL);
            }
        }

        /* 6. Push coherent status snapshot to SoftAP/LED at 2 Hz. */
        if ((++tick_counter % BB_STATUS_PUSH_TICKS) == 0U) {
            bb_status_t st = bb_status(&s_core);
            bb_sensor_health_t mpu_h = sensor_health_from_flags(s_mpu_ok, s_mpu_recent_ok, s_mpu_read_err);
            bb_sensor_health_t spi_h = sensor_health_from_flags(s_spi_imu_ok, s_spi_imu_recent_ok, s_spi_imu_read_err);
            bb_interface_status_t ui_st = {
                .state = map_interface_state(&st),
                .imu_i2c_ok = (mpu_h == BB_SENSOR_HEALTH_OK),
                .imu_spi_ok = (spi_h == BB_SENSOR_HEALTH_OK),
                .sd_ok = (s_writer_ok && bb_storage_get_status() == BB_STORAGE_STATUS_READY),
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
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 Motion Event Black Box starting...");

    /* 1. Bring up SoftAP + HTTP + local status first so DEGRADED telemetry is always reachable. */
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
            s_sd_ok = true;
            s_next_event_id = discover_next_event_id();
            ESP_LOGI(TAG, "microSD ready; next event_id = %lu", (unsigned long)s_next_event_id);
        } else {
            ESP_LOGE(TAG, "microSD init/self-test failed (status=%s)",
                     bb_storage_status_to_str(bb_storage_get_status()));
        }
    }

    /* 3. Init MPU6050 (I2C_NUM_0) if physical pins are configured. */
    if (BB_MPU_PIN_SDA != GPIO_NUM_NC && BB_MPU_PIN_SCL != GPIO_NUM_NC) {
        bb_mpu6050_config_t mpu_cfg = BB_MPU6050_CONFIG_DEFAULT();
        mpu_cfg.i2c_port     = BB_MPU_I2C_PORT;
        mpu_cfg.sda_io_num   = BB_MPU_PIN_SDA;
        mpu_cfg.scl_io_num   = BB_MPU_PIN_SCL;
        mpu_cfg.dev_addr     = BB_MPU_I2C_ADDR;
        mpu_cfg.scl_speed_hz = BB_MPU_SCL_HZ;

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

    /* 5. Initialize single-owner blackbox_core with static bounded buffers. */
    bb_config_t core_cfg = {
        .trigger_sensor = BB_SENSOR_0,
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
        return;
    }

    /* 6. Create FreeRTOS handoff queues and start component-owned Storage writer before Core. */
    s_q_write_req  = xQueueCreate(BB_WRITE_REQ_QUEUE_DEPTH, sizeof(bb_write_req_t));
    s_q_write_done = xQueueCreate(BB_WRITE_DONE_QUEUE_DEPTH, sizeof(bb_write_done_t));
    if (s_q_write_req == NULL || s_q_write_done == NULL) {
        ESP_LOGE(TAG, "Queue creation failed");
        return;
    }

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

    BaseType_t ok_c = xTaskCreatePinnedToCore(
        capture_core_task, "capture_core",
        BB_CAPTURE_TASK_STACK, NULL, BB_CAPTURE_TASK_PRIO, NULL, BB_CAPTURE_TASK_CORE);

    if (ok_c != pdPASS) {
        ESP_LOGE(TAG, "FreeRTOS capture_core task creation failed");
        return;
    }

    ESP_LOGI(TAG, "System tasks running (MPU=%d, SPI_IMU=%d, SD=%d, WRITER=%d)",
             (int)s_mpu_ok, (int)s_spi_imu_ok, (int)s_sd_ok, (int)s_writer_ok);
}
