/*
 * Native ESP-IDF v5.4.4 BMI160 SPI Driver for Motion Event Black Box.
 *
 * Clean-room C implementation referencing:
 * - Bosch Sensortec BMI160 Datasheet (BST-BMI160-DS000-07)
 * - Bosch Sensortec BMI160_SensorAPI: https://github.com/boschsensortec/BMI160_SensorAPI
 */

#include "bb_bmi160_spi.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "BB_BMI160_SPI";

/* BMI160 Register Map */
#define BMI160_REG_CHIP_ID      0x00U
#define BMI160_REG_PMU_STATUS   0x03U
#define BMI160_REG_GYR_DATA     0x0CU   /* 0x0C..0x17: GYR(6B) + ACC(6B) = 12B */
#define BMI160_REG_STATUS       0x1BU
#define BMI160_REG_ACC_CONF     0x40U
#define BMI160_REG_ACC_RANGE    0x41U
#define BMI160_REG_GYR_CONF     0x42U
#define BMI160_REG_GYR_RANGE    0x43U
#define BMI160_REG_CMD          0x7EU
#define BMI160_REG_SPI_DUMMY    0x7FU

/* BMI160 Commands */
#define BMI160_CMD_ACC_SUSPEND  0x10U
#define BMI160_CMD_ACC_NORMAL   0x11U
#define BMI160_CMD_GYR_SUSPEND  0x14U
#define BMI160_CMD_GYR_NORMAL   0x15U
#define BMI160_CMD_SOFT_RESET   0xB6U

/* 100 Hz ODR, normal bandwidth (bwp=2, odr=8 -> 0x28) */
#define BMI160_CONF_100HZ_NORM  0x28U

#define BMI160_SPI_READ_BIT     0x80U
#define BMI160_SPI_WRITE_MASK   0x7FU
#define BMI160_MAX_XFER_BYTES   16U
#define BMI160_STATUS_DRDY_ACC  (1U << 7)
#define BMI160_STATUS_DRDY_GYR  (1U << 6)
#define BMI160_STATUS_DRDY_BOTH (BMI160_STATUS_DRDY_ACC | BMI160_STATUS_DRDY_GYR)

static spi_device_handle_t s_spi_dev = NULL;
static spi_host_device_t s_host_id = SPI3_HOST;
static bool s_bus_owned = false;
static bool s_initialized = false;
static bb_bmi160_accel_range_t s_accel_range = BB_BMI160_ACCEL_RANGE_16G;
static bb_bmi160_gyro_range_t s_gyro_range = BB_BMI160_GYRO_RANGE_2000DPS;

/* DMA-safe 4-byte aligned static transfer buffers */
static uint8_t s_tx_buf[BMI160_MAX_XFER_BYTES] __attribute__((aligned(4)));
static uint8_t s_rx_buf[BMI160_MAX_XFER_BYTES] __attribute__((aligned(4)));

static bool is_valid_spi_host(spi_host_device_t host)
{
    return (host == SPI2_HOST) || (host == SPI3_HOST);
}

static bool is_valid_accel_range(bb_bmi160_accel_range_t r)
{
    return (r == BB_BMI160_ACCEL_RANGE_2G) || (r == BB_BMI160_ACCEL_RANGE_4G) ||
           (r == BB_BMI160_ACCEL_RANGE_8G) || (r == BB_BMI160_ACCEL_RANGE_16G);
}

static bool is_valid_gyro_range(bb_bmi160_gyro_range_t r)
{
    return (r == BB_BMI160_GYRO_RANGE_2000DPS) || (r == BB_BMI160_GYRO_RANGE_1000DPS) ||
           (r == BB_BMI160_GYRO_RANGE_500DPS)  || (r == BB_BMI160_GYRO_RANGE_250DPS) ||
           (r == BB_BMI160_GYRO_RANGE_125DPS);
}

static void delay_ms(uint32_t ms)
{
    TickType_t ticks = pdMS_TO_TICKS(ms);
    vTaskDelay((ticks > 0U) ? ticks : 1U);
}

static esp_err_t bmi160_read_regs(uint8_t reg, uint8_t *dst, size_t len);

static esp_err_t bmi160_wait_drdy_internal(uint32_t timeout_ms)
{
    uint32_t max_polls = (timeout_ms + BB_BMI160_FIRST_DRDY_POLL_MS - 1U) /
                         BB_BMI160_FIRST_DRDY_POLL_MS + 1U;
    int64_t start_us = esp_timer_get_time();

    for (uint32_t i = 0U; i < max_polls; i++) {
        uint8_t status = 0U;
        esp_err_t err = bmi160_read_regs(BMI160_REG_STATUS, &status, 1U);
        if (err != ESP_OK) {
            return err;
        }
        if ((status & BMI160_STATUS_DRDY_BOTH) == BMI160_STATUS_DRDY_BOTH) {
            return ESP_OK;
        }
        if (timeout_ms == 0U) {
            break;
        }
        if (start_us >= 0) {
            int64_t now_us = esp_timer_get_time();
            if (now_us >= start_us &&
                (now_us - start_us) >= ((int64_t)timeout_ms * 1000LL)) {
                break;
            }
        }
        if ((i + 1U) < max_polls) {
            delay_ms(BB_BMI160_FIRST_DRDY_POLL_MS);
        }
    }

    ESP_LOGE(TAG, "BMI160 first data-ready timeout (%lu ms)", (unsigned long)timeout_ms);
    return ESP_ERR_TIMEOUT;
}

static esp_err_t bmi160_read_regs(uint8_t reg, uint8_t *dst, size_t len)
{
    if (s_spi_dev == NULL || dst == NULL || len == 0U || (len + 1U) > BMI160_MAX_XFER_BYTES) {
        return ESP_ERR_INVALID_ARG;
    }

    memset(s_tx_buf, 0, len + 1U);
    memset(s_rx_buf, 0, len + 1U);
    s_tx_buf[0] = (uint8_t)(reg | BMI160_SPI_READ_BIT);

    spi_transaction_t t;
    memset(&t, 0, sizeof(t));
    t.length = (len + 1U) * 8U;
    t.tx_buffer = s_tx_buf;
    t.rx_buffer = s_rx_buf;

    esp_err_t err = spi_device_transmit(s_spi_dev, &t);
    if (err == ESP_OK) {
        memcpy(dst, &s_rx_buf[1], len);
    }
    return err;
}

static esp_err_t bmi160_write_reg(uint8_t reg, uint8_t val)
{
    if (s_spi_dev == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    s_tx_buf[0] = (uint8_t)(reg & BMI160_SPI_WRITE_MASK);
    s_tx_buf[1] = val;

    spi_transaction_t t;
    memset(&t, 0, sizeof(t));
    t.length = 16U;
    t.tx_buffer = s_tx_buf;
    t.rx_buffer = NULL;

    return spi_device_transmit(s_spi_dev, &t);
}

static int32_t scale_accel_mg(int16_t raw, bb_bmi160_accel_range_t range)
{
    int64_t full_scale_mg = 16000LL;
    switch (range) {
        case BB_BMI160_ACCEL_RANGE_2G:  full_scale_mg = 2000LL;  break;
        case BB_BMI160_ACCEL_RANGE_4G:  full_scale_mg = 4000LL;  break;
        case BB_BMI160_ACCEL_RANGE_8G:  full_scale_mg = 8000LL;  break;
        case BB_BMI160_ACCEL_RANGE_16G: full_scale_mg = 16000LL; break;
        default: break;
    }
    int64_t num = (int64_t)raw * full_scale_mg;
    return (int32_t)((num >= 0) ? ((num + 16384LL) / 32768LL) : ((num - 16384LL) / 32768LL));
}

static int32_t scale_gyro_mdps(int16_t raw, bb_bmi160_gyro_range_t range)
{
    int64_t full_scale_mdps = 2000000LL;
    switch (range) {
        case BB_BMI160_GYRO_RANGE_2000DPS: full_scale_mdps = 2000000LL; break;
        case BB_BMI160_GYRO_RANGE_1000DPS: full_scale_mdps = 1000000LL; break;
        case BB_BMI160_GYRO_RANGE_500DPS:  full_scale_mdps = 500000LL;  break;
        case BB_BMI160_GYRO_RANGE_250DPS:  full_scale_mdps = 250000LL;  break;
        case BB_BMI160_GYRO_RANGE_125DPS:  full_scale_mdps = 125000LL;  break;
        default: break;
    }
    int64_t num = (int64_t)raw * full_scale_mdps;
    return (int32_t)((num >= 0) ? ((num + 16384LL) / 32768LL) : ((num - 16384LL) / 32768LL));
}

static void bmi160_rollback(void)
{
    if (s_spi_dev != NULL) {
        (void)spi_bus_remove_device(s_spi_dev);
        s_spi_dev = NULL;
    }
    if (s_bus_owned) {
        (void)spi_bus_free(s_host_id);
        s_bus_owned = false;
    }
    s_initialized = false;
}

esp_err_t bb_bmi160_init(const bb_bmi160_config_t *cfg)
{
    if (cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (!is_valid_spi_host(cfg->host_id) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(cfg->cs_io_num) ||
        cfg->clock_speed_hz < BB_BMI160_SPI_MIN_CLOCK_HZ ||
        cfg->clock_speed_hz > BB_BMI160_SPI_MAX_CLOCK_HZ ||
        !is_valid_accel_range(cfg->accel_range) ||
        !is_valid_gyro_range(cfg->gyro_range)) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->manage_spi_bus) {
        if (!GPIO_IS_VALID_OUTPUT_GPIO(cfg->mosi_io_num) ||
            !GPIO_IS_VALID_GPIO(cfg->miso_io_num) ||
            !GPIO_IS_VALID_OUTPUT_GPIO(cfg->sclk_io_num)) {
            return ESP_ERR_INVALID_ARG;
        }
    }

    s_host_id = cfg->host_id;
    s_bus_owned = false;
    s_spi_dev = NULL;

    if (cfg->manage_spi_bus) {
        spi_bus_config_t buscfg;
        memset(&buscfg, 0, sizeof(buscfg));
        buscfg.mosi_io_num = cfg->mosi_io_num;
        buscfg.miso_io_num = cfg->miso_io_num;
        buscfg.sclk_io_num = cfg->sclk_io_num;
        buscfg.quadwp_io_num = -1;
        buscfg.quadhd_io_num = -1;
        buscfg.max_transfer_sz = 64;

        esp_err_t err = spi_bus_initialize(cfg->host_id, &buscfg, SPI_DMA_CH_AUTO);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "spi_bus_initialize failed: %s", esp_err_to_name(err));
            return err;
        }
        s_bus_owned = true;
    }

    spi_device_interface_config_t devcfg;
    memset(&devcfg, 0, sizeof(devcfg));
    devcfg.clock_speed_hz = cfg->clock_speed_hz;
    devcfg.mode = 0;
    devcfg.spics_io_num = cfg->cs_io_num;
    devcfg.queue_size = 1;

    esp_err_t err = spi_bus_add_device(cfg->host_id, &devcfg, &s_spi_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "spi_bus_add_device failed: %s", esp_err_to_name(err));
        bmi160_rollback();
        return err;
    }

    /* 1. Dummy read 0x7F to switch BMI160 into SPI mode */
    uint8_t dummy = 0U;
    err = bmi160_read_regs(BMI160_REG_SPI_DUMMY, &dummy, 1U);
    delay_ms(1U);

    /* 2. Soft reset, then re-enter SPI mode */
    if (err == ESP_OK) {
        err = bmi160_write_reg(BMI160_REG_CMD, BMI160_CMD_SOFT_RESET);
        delay_ms(5U);
    }
    if (err == ESP_OK) {
        err = bmi160_read_regs(BMI160_REG_SPI_DUMMY, &dummy, 1U);
        delay_ms(1U);
    }

    /* 3. Verify CHIP_ID == 0xD1 */
    uint8_t chip_id = 0U;
    if (err == ESP_OK) {
        err = bmi160_read_regs(BMI160_REG_CHIP_ID, &chip_id, 1U);
    }
    if (err == ESP_OK && chip_id != BB_BMI160_CHIP_ID) {
        ESP_LOGE(TAG, "Unexpected CHIP_ID: 0x%02X (expected 0x%02X)", chip_id, BB_BMI160_CHIP_ID);
        err = ESP_ERR_NOT_FOUND;
    }

    /* 4. Configure 100 Hz ODR and full-scale ranges */
    if (err == ESP_OK) {
        err = bmi160_write_reg(BMI160_REG_ACC_CONF, BMI160_CONF_100HZ_NORM);
    }
    if (err == ESP_OK) {
        err = bmi160_write_reg(BMI160_REG_ACC_RANGE, (uint8_t)cfg->accel_range);
    }
    if (err == ESP_OK) {
        err = bmi160_write_reg(BMI160_REG_GYR_CONF, BMI160_CONF_100HZ_NORM);
    }
    if (err == ESP_OK) {
        err = bmi160_write_reg(BMI160_REG_GYR_RANGE, (uint8_t)cfg->gyro_range);
    }

    /* 5. Power up accelerometer (5 ms) and gyroscope (85 ms) */
    if (err == ESP_OK) {
        err = bmi160_write_reg(BMI160_REG_CMD, BMI160_CMD_ACC_NORMAL);
        delay_ms(5U);
    }
    if (err == ESP_OK) {
        err = bmi160_write_reg(BMI160_REG_CMD, BMI160_CMD_GYR_NORMAL);
        delay_ms(85U);
    }

    /* 6. Verify PMU_STATUS normal mode for both accel (bits 5:4 == 1) and gyro (bits 3:2 == 1) */
    uint8_t pmu = 0U;
    if (err == ESP_OK) {
        err = bmi160_read_regs(BMI160_REG_PMU_STATUS, &pmu, 1U);
    }
    if (err == ESP_OK && ((((pmu >> 4) & 0x03U) != 0x01U) || (((pmu >> 2) & 0x03U) != 0x01U))) {
        ESP_LOGE(TAG, "BMI160 PMU_STATUS not normal: 0x%02X", pmu);
        err = ESP_ERR_INVALID_STATE;
    }

    /* 7. Respect >= 12 ms ODR startup settle, then verify bounded first data-ready */
    if (err == ESP_OK) {
        delay_ms(BB_BMI160_ODR_SETTLE_MS);
        err = bmi160_wait_drdy_internal(BB_BMI160_FIRST_DRDY_TIMEOUT_MS);
    }

    if (err != ESP_OK) {
        bmi160_rollback();
        return err;
    }

    s_accel_range = cfg->accel_range;
    s_gyro_range = cfg->gyro_range;
    s_initialized = true;
    ESP_LOGI(TAG, "BMI160 SPI ready (host=%d, cs=%d, clk=%d Hz)",
             (int)cfg->host_id, (int)cfg->cs_io_num, cfg->clock_speed_hz);
    return ESP_OK;
}

esp_err_t bb_bmi160_deinit(void)
{
    if (!s_initialized) {
        return ESP_OK;
    }

    (void)bmi160_write_reg(BMI160_REG_CMD, BMI160_CMD_ACC_SUSPEND);
    (void)bmi160_write_reg(BMI160_REG_CMD, BMI160_CMD_GYR_SUSPEND);
    bmi160_rollback();
    return ESP_OK;
}

esp_err_t bb_bmi160_read_sample(bb_bmi160_sample_t *out_sample)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (out_sample == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t raw[12];
    esp_err_t err = bmi160_read_regs(BMI160_REG_GYR_DATA, raw, sizeof(raw));
    if (err != ESP_OK) {
        return err;
    }

    int64_t ts = esp_timer_get_time();
    if (ts < 0) {
        return ESP_ERR_INVALID_STATE;
    }

    int16_t gx = (int16_t)((uint16_t)raw[0]  | ((uint16_t)raw[1]  << 8));
    int16_t gy = (int16_t)((uint16_t)raw[2]  | ((uint16_t)raw[3]  << 8));
    int16_t gz = (int16_t)((uint16_t)raw[4]  | ((uint16_t)raw[5]  << 8));
    int16_t ax = (int16_t)((uint16_t)raw[6]  | ((uint16_t)raw[7]  << 8));
    int16_t ay = (int16_t)((uint16_t)raw[8]  | ((uint16_t)raw[9]  << 8));
    int16_t az = (int16_t)((uint16_t)raw[10] | ((uint16_t)raw[11] << 8));

    out_sample->timestamp_us = ts;
    out_sample->gyro_x_mdps  = scale_gyro_mdps(gx, s_gyro_range);
    out_sample->gyro_y_mdps  = scale_gyro_mdps(gy, s_gyro_range);
    out_sample->gyro_z_mdps  = scale_gyro_mdps(gz, s_gyro_range);
    out_sample->accel_x_mg   = scale_accel_mg(ax, s_accel_range);
    out_sample->accel_y_mg   = scale_accel_mg(ay, s_accel_range);
    out_sample->accel_z_mg   = scale_accel_mg(az, s_accel_range);
    return ESP_OK;
}

esp_err_t bb_bmi160_self_test(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t chip_id = 0U;
    esp_err_t err = bmi160_read_regs(BMI160_REG_CHIP_ID, &chip_id, 1U);
    if (err != ESP_OK) {
        return err;
    }
    if (chip_id != BB_BMI160_CHIP_ID) {
        return ESP_ERR_NOT_FOUND;
    }

    uint8_t pmu = 0U;
    err = bmi160_read_regs(BMI160_REG_PMU_STATUS, &pmu, 1U);
    if (err != ESP_OK) {
        return err;
    }
    if ((((pmu >> 4) & 0x03U) != 0x01U) || (((pmu >> 2) & 0x03U) != 0x01U)) {
        return ESP_ERR_INVALID_STATE;
    }

    bb_bmi160_sample_t sample;
    return bb_bmi160_read_sample(&sample);
}

bool bb_bmi160_is_initialized(void)
{
    return s_initialized;
}

esp_err_t bb_bmi160_wait_data_ready(uint32_t timeout_ms)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    return bmi160_wait_drdy_internal(timeout_ms);
}
