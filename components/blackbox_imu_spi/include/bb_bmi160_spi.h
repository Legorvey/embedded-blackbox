/*
 * Native ESP-IDF v5.4.4 BMI160 SPI Driver for Motion Event Black Box.
 *
 * Clean-room C implementation referencing:
 * - Bosch Sensortec BMI160 Datasheet (BST-BMI160-DS000-07)
 * - Bosch Sensortec BMI160_SensorAPI: https://github.com/boschsensortec/BMI160_SensorAPI
 */

#ifndef BB_BMI160_SPI_H
#define BB_BMI160_SPI_H

#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BB_BMI160_SPI_MIN_CLOCK_HZ     100000
#define BB_BMI160_SPI_MAX_CLOCK_HZ     10000000
#define BB_BMI160_SPI_DEFAULT_CLOCK_HZ 2000000

/** BMI160 CHIP_ID register (0x00) expected value. */
#define BB_BMI160_CHIP_ID              0xD1U

/** Minimum post-power-up ODR settling delay (>= 1 ODR at 100 Hz) in ms. */
#define BB_BMI160_ODR_SETTLE_MS         12U

/** Bounded timeout for first accel+gyro data-ready after settling in ms. */
#define BB_BMI160_FIRST_DRDY_TIMEOUT_MS 50U

/** Polling interval while waiting for BMI160 STATUS data-ready bits in ms. */
#define BB_BMI160_FIRST_DRDY_POLL_MS    2U

typedef enum {
    BB_BMI160_ACCEL_RANGE_2G  = 0x03,
    BB_BMI160_ACCEL_RANGE_4G  = 0x05,
    BB_BMI160_ACCEL_RANGE_8G  = 0x08,
    BB_BMI160_ACCEL_RANGE_16G = 0x0C
} bb_bmi160_accel_range_t;

typedef enum {
    BB_BMI160_GYRO_RANGE_2000DPS = 0x00,
    BB_BMI160_GYRO_RANGE_1000DPS = 0x01,
    BB_BMI160_GYRO_RANGE_500DPS  = 0x02,
    BB_BMI160_GYRO_RANGE_250DPS  = 0x03,
    BB_BMI160_GYRO_RANGE_125DPS  = 0x04
} bb_bmi160_gyro_range_t;

typedef struct {
    spi_host_device_t host_id;          /**< SPI2_HOST or SPI3_HOST */
    gpio_num_t mosi_io_num;             /**< MOSI pin (ignored if manage_spi_bus == false) */
    gpio_num_t miso_io_num;             /**< MISO pin (ignored if manage_spi_bus == false) */
    gpio_num_t sclk_io_num;             /**< SCLK pin (ignored if manage_spi_bus == false) */
    gpio_num_t cs_io_num;               /**< Dedicated BMI160 CS pin (required) */
    int clock_speed_hz;                 /**< 100000..10000000 Hz (default 2000000) */
    bb_bmi160_accel_range_t accel_range;/**< Accelerometer full-scale range */
    bb_bmi160_gyro_range_t gyro_range;  /**< Gyroscope full-scale range */
    bool manage_spi_bus;                /**< true: init/free bus; false: external bus owner */
} bb_bmi160_config_t;

typedef struct {
    int64_t timestamp_us;               /**< esp_timer_get_time() (>= 0) */
    int32_t accel_x_mg;                 /**< X-axis acceleration (milli-g) */
    int32_t accel_y_mg;                 /**< Y-axis acceleration (milli-g) */
    int32_t accel_z_mg;                 /**< Z-axis acceleration (milli-g) */
    int32_t gyro_x_mdps;                /**< X-axis angular rate (milli-deg/s) */
    int32_t gyro_y_mdps;                /**< Y-axis angular rate (milli-deg/s) */
    int32_t gyro_z_mdps;                /**< Z-axis angular rate (milli-deg/s) */
} bb_bmi160_sample_t;

#define BB_BMI160_CONFIG_DEFAULT() { \
    .host_id = SPI3_HOST, \
    .mosi_io_num = GPIO_NUM_NC, \
    .miso_io_num = GPIO_NUM_NC, \
    .sclk_io_num = GPIO_NUM_NC, \
    .cs_io_num = GPIO_NUM_NC, \
    .clock_speed_hz = BB_BMI160_SPI_DEFAULT_CLOCK_HZ, \
    .accel_range = BB_BMI160_ACCEL_RANGE_16G, \
    .gyro_range = BB_BMI160_GYRO_RANGE_2000DPS, \
    .manage_spi_bus = true \
}

/**
 * @brief Initialize SPI bus/device and configure BMI160 (100 Hz normal mode).
 * @note Single-owner contract: caller must serialize all bb_bmi160_* calls.
 */
esp_err_t bb_bmi160_init(const bb_bmi160_config_t *cfg);

/**
 * @brief Suspend BMI160, remove SPI device, and free SPI bus if owned.
 */
esp_err_t bb_bmi160_deinit(void);

/**
 * @brief Burst-read 6-axis accel + gyro sample in fixed-point mg and mdps.
 */
esp_err_t bb_bmi160_read_sample(bb_bmi160_sample_t *out_sample);

/**
 * @brief Verify CHIP_ID (0xD1), PMU_STATUS normal mode, and 1 sample read.
 */
esp_err_t bb_bmi160_self_test(void);

/**
 * @brief Return true if the BMI160 driver has been initialized successfully.
 */
bool bb_bmi160_is_initialized(void);

/**
 * @brief Wait boundedly until BMI160 STATUS reports both accel and gyro data ready.
 *
 * Checks hardware DRDY bits in STATUS (0x1B) without inspecting measurement values.
 */
esp_err_t bb_bmi160_wait_data_ready(uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* BB_BMI160_SPI_H */
