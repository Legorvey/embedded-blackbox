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

/* Paket data status gabungan (dari blackbox_core & internal interface) */
typedef struct {
    bb_sys_state_t state;
    bool imu_i2c_ok;
    bool imu_spi_ok;
    bool sd_ok;
    uint32_t event_count;
    bool ap_active;
    uint8_t connected_clients;
} bb_interface_status_t;

/**
 * @brief Extended Phase 10 configuration for Storage integration and optional OLED.
 */
typedef struct {
    const char *storage_mount_point;        /**< Must match blackbox_storage mount_point (e.g. "/sdcard") */
    uint8_t max_concurrent_downloads;       /**< 1..3 (must remain <= storage max_open_files - 1) */
    bb_oled_ssd1306_config_t oled;          /**< Optional SSD1306 OLED candidate config (disabled by default) */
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
        .flip_display = false \
    } \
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

#ifdef __cplusplus
}
#endif

#endif /* BLACKBOX_INTERFACE_H */
