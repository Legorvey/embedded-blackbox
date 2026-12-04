/*
 * Provenance & Status Notice (Local Migration & Hardening Workbench Copy):
 * - Original contributor: Fakih (blackbox_interface/components/blackbox_interface/).
 * - Adapted for native ESP-IDF v5.4.4 compatibility, lifecycle hardening,
 *   real Storage-backed HTTP event listing/streaming, and optional SSD1306 OLED.
 * - License and public repository publication authorization are pending explicit
 *   contributor approval. Do NOT assign an MIT license or publish without approval.
 */

#ifndef BLACKBOX_INTERFACE_H
#define BLACKBOX_INTERFACE_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "bb_oled_ssd1306.h"
#include "blackbox_task_contracts.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Default bounded number of completed event files displayed on the HTTP dashboard. */
#define BB_INTERFACE_DEFAULT_MAX_LIST_EVENTS    32U

/* Status operasional utama Black Box */
typedef enum {
    BB_STATE_BOOT = 0,
    BB_STATE_IDLE,
    BB_STATE_RECORDING,
    BB_STATE_FAULT
} bb_sys_state_t;

/** Explicit per-sensor health state distinguishing init-only from valid reads. */
typedef enum {
    BB_SENSOR_HEALTH_UNAVAILABLE = 0, /**< Not initialized / no producer telemetry yet */
    BB_SENSOR_HEALTH_INIT_ONLY   = 1, /**< Initialized, awaiting valid recent measurement */
    BB_SENSOR_HEALTH_OK          = 2, /**< Initialized with valid recent measurement */
    BB_SENSOR_HEALTH_FAULT       = 3  /**< Initialized but reporting read errors */
} bb_sensor_health_t;

/* Paket data status gabungan (dari blackbox_core & internal interface) */
typedef struct {
    bb_sys_state_t state;
    bool imu_i2c_ok;
    bool imu_spi_ok;
    bool sd_ok;
    uint32_t event_count;
    bool ap_active;
    uint8_t connected_clients;
    bool status_valid;                  /**< true once Core/main has pushed a status snapshot */
    bool sensor_health_explicit;        /**< true when imu_*_health fields are explicitly populated */
    bb_sensor_health_t imu_i2c_health;  /**< Explicit MPU6050 health state */
    bb_sensor_health_t imu_spi_health;  /**< Explicit BMI160/SPI IMU health state */
} bb_interface_status_t;

/**
 * @brief Extended configuration for Storage integration, OLED, and task ownership.
 */
typedef struct {
    const char *storage_mount_point;        /**< Must match blackbox_storage mount_point (e.g. "/sdcard") */
    uint8_t max_concurrent_downloads;       /**< 1..3 (must remain <= storage max_open_files - 1) */
    bb_oled_ssd1306_config_t oled;          /**< Optional SSD1306 OLED candidate config (disabled by default) */
    bb_ui_oled_task_config_t ui_task;       /**< FreeRTOS ui_oled_task scheduling config */
    int32_t httpd_core_id;                  /**< FreeRTOS core affinity for httpd (0) */
    uint32_t httpd_priority;                /**< Task priority for httpd (5) */
    uint32_t httpd_stack_bytes;             /**< Stack size in bytes for httpd (8192) */
} bb_interface_config_t;

#ifdef CONFIG_BB_INTERFACE_STORAGE_MOUNT_POINT
#define BB_INTERFACE_CFG_DEFAULT_MOUNT CONFIG_BB_INTERFACE_STORAGE_MOUNT_POINT
#else
#define BB_INTERFACE_CFG_DEFAULT_MOUNT "/sdcard"
#endif

#ifdef CONFIG_BB_INTERFACE_MAX_CONCURRENT_DOWNLOADS
#define BB_INTERFACE_CFG_DEFAULT_MAX_DL CONFIG_BB_INTERFACE_MAX_CONCURRENT_DOWNLOADS
#else
#define BB_INTERFACE_CFG_DEFAULT_MAX_DL 1U
#endif

#ifdef CONFIG_BB_INTERFACE_OLED_ENABLE
#define BB_INTERFACE_CFG_DEFAULT_OLED_EN true
#else
#define BB_INTERFACE_CFG_DEFAULT_OLED_EN false
#endif

#ifdef CONFIG_BB_INTERFACE_OLED_I2C_ADDR
#define BB_INTERFACE_CFG_DEFAULT_OLED_ADDR CONFIG_BB_INTERFACE_OLED_I2C_ADDR
#else
#define BB_INTERFACE_CFG_DEFAULT_OLED_ADDR BB_OLED_I2C_ADDR_PRIMARY
#endif

#ifdef CONFIG_BB_INTERFACE_OLED_HEIGHT
#define BB_INTERFACE_CFG_DEFAULT_OLED_H ((bb_oled_height_t)CONFIG_BB_INTERFACE_OLED_HEIGHT)
#else
#define BB_INTERFACE_CFG_DEFAULT_OLED_H BB_OLED_HEIGHT_64
#endif

#ifdef CONFIG_BB_INTERFACE_OLED_I2C_CLOCK_HZ
#define BB_INTERFACE_CFG_DEFAULT_OLED_CLK CONFIG_BB_INTERFACE_OLED_I2C_CLOCK_HZ
#else
#define BB_INTERFACE_CFG_DEFAULT_OLED_CLK BB_OLED_I2C_MAX_CLOCK_HZ
#endif

#ifdef CONFIG_BB_INTERFACE_UI_TASK_STACK_SIZE
#define BB_INTERFACE_CFG_DEFAULT_UI_STACK CONFIG_BB_INTERFACE_UI_TASK_STACK_SIZE
#else
#define BB_INTERFACE_CFG_DEFAULT_UI_STACK 4096U
#endif

#ifdef CONFIG_BB_INTERFACE_UI_TASK_PRIORITY
#define BB_INTERFACE_CFG_DEFAULT_UI_PRIO CONFIG_BB_INTERFACE_UI_TASK_PRIORITY
#else
#define BB_INTERFACE_CFG_DEFAULT_UI_PRIO 2U
#endif

#ifdef CONFIG_BB_INTERFACE_UI_TASK_PERIOD_MS
#define BB_INTERFACE_CFG_DEFAULT_UI_PERIOD CONFIG_BB_INTERFACE_UI_TASK_PERIOD_MS
#else
#define BB_INTERFACE_CFG_DEFAULT_UI_PERIOD 500U
#endif

#ifdef CONFIG_BB_INTERFACE_HTTPD_STACK_SIZE
#define BB_INTERFACE_CFG_DEFAULT_HTTPD_STACK CONFIG_BB_INTERFACE_HTTPD_STACK_SIZE
#else
#define BB_INTERFACE_CFG_DEFAULT_HTTPD_STACK 8192U
#endif

#define BB_INTERFACE_CONFIG_DEFAULT() { \
    .storage_mount_point = BB_INTERFACE_CFG_DEFAULT_MOUNT, \
    .max_concurrent_downloads = (uint8_t)(BB_INTERFACE_CFG_DEFAULT_MAX_DL), \
    .oled = { \
        .enabled = BB_INTERFACE_CFG_DEFAULT_OLED_EN, \
        .manage_i2c_bus = false, \
        .existing_bus = NULL, \
        .i2c_port = I2C_NUM_0, \
        .sda_io_num = GPIO_NUM_NC, \
        .scl_io_num = GPIO_NUM_NC, \
        .i2c_addr = (uint8_t)(BB_INTERFACE_CFG_DEFAULT_OLED_ADDR), \
        .scl_speed_hz = (uint32_t)(BB_INTERFACE_CFG_DEFAULT_OLED_CLK), \
        .height = BB_INTERFACE_CFG_DEFAULT_OLED_H, \
        .flip_display = false, \
        .i2c_timeout_ms = BB_OLED_I2C_TIMEOUT_MS \
    }, \
    .ui_task = { \
        .core_id = 0, \
        .priority = (uint32_t)(BB_INTERFACE_CFG_DEFAULT_UI_PRIO), \
        .stack_bytes = (uint32_t)(BB_INTERFACE_CFG_DEFAULT_UI_STACK), \
        .period_ms = (uint32_t)(BB_INTERFACE_CFG_DEFAULT_UI_PERIOD), \
        .i2c_timeout_ms = BB_OLED_I2C_TIMEOUT_MS, \
        .enabled = BB_INTERFACE_CFG_DEFAULT_OLED_EN \
    }, \
    .httpd_core_id = 0, \
    .httpd_priority = 5U, \
    .httpd_stack_bytes = (uint32_t)(BB_INTERFACE_CFG_DEFAULT_HTTPD_STACK) \
}

/**
 * @brief Inisialisasi blackbox_interface menggunakan konfigurasi eksplisit (Storage & OLED).
 */
esp_err_t bb_interface_init_with_config(const bb_interface_config_t *cfg);

/**
 * @brief Override the status LED GPIO before bb_interface_init() (GPIO_NUM_NC disables LED).
 */
void bb_interface_set_led_gpio(gpio_num_t gpio_num);

/**
 * @brief Inisialisasi driver jaringan, Wi-Fi SoftAP, dan GPIO LED indikator (konfigurasi default).
 */
esp_err_t bb_interface_init(void);

/**
 * @brief Menyalakan Wi-Fi SoftAP, HTTP Web Server, dan FreeRTOS UI Task.
 */
esp_err_t bb_interface_start(void);

/**
 * @brief Menghentikan FreeRTOS UI Task, HTTP Web Server, dan Wi-Fi SoftAP.
 *
 * Hanya menandai state stopped/NULL setelah masing-masing subsistem benar-benar berhenti,
 * sehingga retry stop/deinit tetap aman bila terjadi timeout atau error parsial.
 */
esp_err_t bb_interface_stop(void);

/**
 * @brief Melepas seluruh resource yang dimiliki blackbox_interface.
 *
 * Tidak melepas resource jaringan/OLED/GPIO apabila stop() gagal atau masih ada
 * unduhan file Storage yang aktif.
 */
esp_err_t bb_interface_deinit(void);

/**
 * @brief Menolak unduhan HTTP baru dan menunggu stream aktif selesai sebelum bb_storage_deinit().
 */
esp_err_t bb_interface_quiesce_storage(uint32_t timeout_ms);

/**
 * @brief Mengizinkan kembali unduhan HTTP setelah Storage kembali siap.
 */
void bb_interface_resume_storage(void);

/**
 * @brief Mengembalikan jumlah stream unduhan HTTP yang sedang aktif.
 */
uint32_t bb_interface_get_active_download_count(void);

/**
 * @brief Memperbarui status sistem dari blackbox_core secara thread-safe.
 */
void bb_interface_update_status(const bb_interface_status_t *new_status);

/**
 * @brief Mengambil salinan status sistem terbaru secara thread-safe.
 */
bb_interface_status_t bb_interface_get_status(void);

/**
 * @brief Validate a `bb_ui_oled_task_config_t` structure against FreeRTOS & tick bounds.
 */
esp_err_t bb_interface_validate_ui_task_config(const bb_ui_oled_task_config_t *cfg);

/**
 * @brief Retrieve thread-safe snapshot of `ui_oled_task` telemetry counters.
 */
esp_err_t bb_interface_get_ui_stats(bb_ui_oled_stats_t *out_stats);

#ifdef __cplusplus
}
#endif

#endif /* BLACKBOX_INTERFACE_H */
