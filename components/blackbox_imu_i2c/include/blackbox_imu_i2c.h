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
#include "driver/i2c_master.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Minimum supported MPU6050 I2C clock frequency in Hz (10 kHz). */
#define BB_MPU6050_I2C_MIN_CLOCK_HZ     10000U

/** Maximum supported MPU6050 I2C Fast-Mode clock frequency in Hz (400 kHz). */
#define BB_MPU6050_I2C_MAX_CLOCK_HZ     400000U

/** Expected MPU6050 WHO_AM_I register value (0x68). */
#define BB_MPU6050_EXPECTED_WHO_AM_I    0x68U

/** Wake-up / PLL start-up stabilization delay in ms (>= 30 ms per MPU6050 spec). */
#define BB_MPU6050_WAKEUP_DELAY_MS      35U

/** Post-configuration settling delay in ms (1 sample period at 100 Hz ODR). */
#define BB_MPU6050_SETTLE_DELAY_MS      10U

/** Default bounded I2C transaction timeout in ms (10 ms = 1 sample period at 100 Hz). */
#define BB_MPU6050_DEFAULT_I2C_TIMEOUT_MS 10U

/** Maximum allowed bounded I2C transaction timeout in ms. */
#define BB_MPU6050_MAX_I2C_TIMEOUT_MS   100U

typedef enum {
    BB_MPU6050_ACCEL_2G  = 0,
    BB_MPU6050_ACCEL_4G  = 1,
    BB_MPU6050_ACCEL_8G  = 2,
    BB_MPU6050_ACCEL_16G = 3,
} bb_mpu6050_accel_range_t;

typedef enum {
    BB_MPU6050_GYRO_250DPS  = 0,
    BB_MPU6050_GYRO_500DPS  = 1,
    BB_MPU6050_GYRO_1000DPS = 2,
    BB_MPU6050_GYRO_2000DPS = 3,
} bb_mpu6050_gyro_range_t;

/**
 * @brief Konfigurasi driver MPU6050 I2C (ESP-IDF v5.4.4 i2c_master).
 *
 * @note Bus & Lifecycle Ownership:
 *       While ESP-IDF `i2c_master` serializes bus transactions per bus via its
 *       internal `bus_lock_mux`, this driver's lifecycle state (`init`/`deinit`)
 *       is NOT protected by an internal mutex. All `bb_mpu6050_*` calls should
 *       be owned by a single task or externally serialized.
 */
typedef struct {
    i2c_port_num_t i2c_port;                     /**< I2C_NUM_0 atau I2C_NUM_1 */
    gpio_num_t sda_io_num;                       /**< Pin SDA (diabaikan jika manage_i2c_bus = false) */
    gpio_num_t scl_io_num;                       /**< Pin SCL (diabaikan jika manage_i2c_bus = false) */
    uint8_t dev_addr;                            /**< 0x68 (AD0=GND) atau 0x69 (AD0=3V3) */
    uint32_t scl_speed_hz;                       /**< Kecepatan I2C (10000..400000 Hz, default 400000) */
    bb_mpu6050_accel_range_t accel_range;        /**< Skala akselerometer (0..3, default +-8g) */
    bb_mpu6050_gyro_range_t gyro_range;          /**< Skala giroskop (0..3, default +-500 dps) */
    bool manage_i2c_bus;                         /**< true = driver buat bus baru; false = pakai existing_bus */
    i2c_master_bus_handle_t existing_bus;        /**< Diisi jika manage_i2c_bus = false (misal berbagi dgn OLED) */
    uint32_t io_timeout_ms;                      /**< Bounded I2C timeout (0 = default 10 ms; max 100 ms) */
} bb_mpu6050_config_t;

/**
 * @brief Satu sampel pembacaan 6-DOF MPU6050 dalam satuan fixed-point mg & mdps.
 */
typedef struct {
    int64_t timestamp_us;       /**< Timestamp dari esp_timer_get_time() (>= 0) */
    int32_t accel_x_mg;         /**< Percepatan X (mg) */
    int32_t accel_y_mg;         /**< Percepatan Y (mg) */
    int32_t accel_z_mg;         /**< Percepatan Z (mg) */
    int32_t gyro_x_mdps;        /**< Kecepatan sudut X (mdps) */
    int32_t gyro_y_mdps;        /**< Kecepatan sudut Y (mdps) */
    int32_t gyro_z_mdps;        /**< Kecepatan sudut Z (mdps) */
    int16_t temp_c_x100;        /**< Suhu internal chip (misal 2850 = 28.50 C) */
} bb_mpu6050_sample_t;

#define BB_MPU6050_CONFIG_DEFAULT() {          \
    .i2c_port = I2C_NUM_0,                     \
    .sda_io_num = GPIO_NUM_8,                  \
    .scl_io_num = GPIO_NUM_9,                  \
    .dev_addr = 0x68,                          \
    .scl_speed_hz = BB_MPU6050_I2C_MAX_CLOCK_HZ, \
    .accel_range = BB_MPU6050_ACCEL_8G,        \
    .gyro_range = BB_MPU6050_GYRO_500DPS,      \
    .manage_i2c_bus = true,                    \
    .existing_bus = NULL,                      \
    .io_timeout_ms = BB_MPU6050_DEFAULT_I2C_TIMEOUT_MS \
}

/**
 * @brief Menginisialisasi bus/device I2C, memvalidasi `WHO_AM_I == 0x68`, dan
 *        membangunkan MPU6050 (100 Hz ODR, DLPF 44 Hz) beserta jeda stabilisasi.
 */
esp_err_t bb_mpu6050_init(const bb_mpu6050_config_t *cfg);

/**
 * @brief Melepas device I2C (dan membebaskan bus I2C jika manage_i2c_bus = true).
 */
esp_err_t bb_mpu6050_deinit(void);

/**
 * @brief Membaca 1 sampel lengkap (Accel mg + Gyro mdps + Temp) dari MPU6050.
 */
esp_err_t bb_mpu6050_read_sample(bb_mpu6050_sample_t *out_sample);

/**
 * @brief Memeriksa komunikasi I2C, identitas `WHO_AM_I == 0x68`, dan 1 kali pembacaan sampel.
 *
 * @note Ini adalah pemeriksaan komunikasi/identitas chip, BUKAN factory-trim
 *       electrostatic self-test (`SELF_TEST_X..A`).
 */
esp_err_t bb_mpu6050_self_test(void);

/**
 * @brief Return true if the MPU6050 driver has been initialized successfully.
 */
bool bb_mpu6050_is_initialized(void);

/**
 * @brief Update the bounded I2C transaction timeout (1 .. BB_MPU6050_MAX_I2C_TIMEOUT_MS).
 */
esp_err_t bb_mpu6050_set_io_timeout_ms(uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif
