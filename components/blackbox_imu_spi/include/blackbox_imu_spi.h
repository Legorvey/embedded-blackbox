/*
 * Provenance & Status Notice (Local Hardening Workbench Copy):
 * - Original source submitted via team chat by Abraham (blackbox_imu_sensors).
 * - Authorship split between Abraham and Dzikra remains unconfirmed.
 * - License and public repository publication authorization are pending.
 * - Do NOT assign an MIT license or publish without explicit contributor approval.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Minimum supported ADXL345 SPI clock frequency in Hz (conservative lower bound). */
#define BB_ADXL345_SPI_MIN_CLOCK_HZ     100000

/** Maximum ADXL345 SPI clock frequency in Hz per ADXL345 datasheet Rev. G (5 MHz). */
#define BB_ADXL345_SPI_MAX_CLOCK_HZ     5000000

/** Default ADXL345 SPI clock frequency in Hz (2 MHz). */
#define BB_ADXL345_SPI_DEFAULT_CLOCK_HZ 2000000

/**
 * @brief Konfigurasi driver ADXL345 SPI.
 *
 * @note Bus Ownership Contract:
 *       - Dedicated bus (`manage_spi_bus = true`, recommended on `SPI3_HOST`):
 *         driver initializes the SPI bus with `max_transfer_sz = 64` and frees it
 *         on `bb_adxl345_deinit()`.
 *       - Shared bus (`manage_spi_bus = false`, e.g., sharing `SPI2_HOST` with
 *         `blackbox_storage`): external bus owner MUST initialize the bus with
 *         `SPI_DMA_CH_AUTO`, `max_transfer_sz >= 4000`, and hold all co-resident
 *         CS lines HIGH before calling `bb_adxl345_init()`.
 */
typedef struct {
    spi_host_device_t host_id;  /**< SPI2_HOST atau SPI3_HOST */
    gpio_num_t mosi_io_num;     /**< Pin MOSI (diabaikan jika manage_spi_bus = false) */
    gpio_num_t miso_io_num;     /**< Pin MISO (diabaikan jika manage_spi_bus = false) */
    gpio_num_t sclk_io_num;     /**< Pin SCLK (diabaikan jika manage_spi_bus = false) */
    gpio_num_t cs_io_num;       /**< Pin Chip Select khusus ADXL345 (wajib valid) */
    int clock_speed_hz;         /**< Kecepatan clock SPI (100000..5000000 Hz, default 2000000) */
    bool manage_spi_bus;        /**< true = init/free bus di driver ini; false = bus di-init Core */
} bb_adxl345_config_t;

/**
 * @brief Satu sampel pembacaan ADXL345 dalam satuan fixed-point milli-g (mg).
 */
typedef struct {
    int64_t timestamp_us;       /**< Timestamp dari esp_timer_get_time() (>= 0) */
    int32_t accel_x_mg;         /**< Percepatan sumbu X (mg) */
    int32_t accel_y_mg;         /**< Percepatan sumbu Y (mg) */
    int32_t accel_z_mg;         /**< Percepatan sumbu Z (mg) */
} bb_adxl345_sample_t;

#define BB_ADXL345_CONFIG_DEFAULT() { \
    .host_id = SPI3_HOST,             \
    .mosi_io_num = GPIO_NUM_11,       \
    .miso_io_num = GPIO_NUM_13,       \
    .sclk_io_num = GPIO_NUM_12,       \
    .cs_io_num = GPIO_NUM_10,         \
    .clock_speed_hz = BB_ADXL345_SPI_DEFAULT_CLOCK_HZ, \
    .manage_spi_bus = true            \
}

/**
 * @brief Menginisialisasi bus/device SPI dan mengonfigurasi sensor ADXL345 (100 Hz, Full-Res +-16g).
 *
 * @note Single-task ownership: driver tidak memiliki mutex internal. Seluruh panggilan
 *       `bb_adxl345_*` harus dijalankan dari satu task atau diserialisasi oleh pemanggil.
 */
esp_err_t bb_adxl345_init(const bb_adxl345_config_t *cfg);

/**
 * @brief Melepas device SPI (dan membebaskan bus SPI jika manage_spi_bus = true).
 */
esp_err_t bb_adxl345_deinit(void);

/**
 * @brief Membaca 1 sampel percepatan X, Y, Z dari ADXL345 dalam satuan mg.
 */
esp_err_t bb_adxl345_read_sample(bb_adxl345_sample_t *out_sample);

/**
 * @brief Memeriksa komunikasi SPI dan identitas chip (`DEVID == 0xE5`) serta
 *        melakukan 1 kali pembacaan sampel.
 *
 * @note Ini adalah pemeriksaan komunikasi/identitas chip, BUKAN electrostatic
 *       mechanical self-test (`DATA_FORMAT` bit 7 `SELF_TEST`).
 */
esp_err_t bb_adxl345_self_test(void);

#ifdef __cplusplus
}
#endif
