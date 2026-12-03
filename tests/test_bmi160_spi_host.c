#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "bb_bmi160_spi.h"

/* Mock state */
static uint8_t s_mock_regs[256];
static bool s_mock_bus_inited = false;
static bool s_mock_dev_added = false;
static bool s_mock_fail_xfer = false;
static int64_t s_mock_time_us = 1000000LL;
static uint8_t s_last_tx_reg = 0U;

esp_err_t spi_bus_initialize(spi_host_device_t h, const spi_bus_config_t *c, spi_dma_chan_t dma)
{
    (void)h; (void)c; (void)dma;
    if (s_mock_bus_inited) return ESP_ERR_INVALID_STATE;
    s_mock_bus_inited = true;
    return ESP_OK;
}
esp_err_t spi_bus_free(spi_host_device_t h)
{
    (void)h;
    s_mock_bus_inited = false;
    return ESP_OK;
}
esp_err_t spi_bus_add_device(spi_host_device_t h, const spi_device_interface_config_t *d, spi_device_handle_t *out)
{
    (void)h;
    assert(d->mode == 0);
    s_mock_dev_added = true;
    *out = (spi_device_handle_t)0x1234;
    return ESP_OK;
}
esp_err_t spi_bus_remove_device(spi_device_handle_t dev)
{
    (void)dev;
    s_mock_dev_added = false;
    return ESP_OK;
}
esp_err_t spi_device_transmit(spi_device_handle_t dev, spi_transaction_t *t)
{
    (void)dev;
    if (s_mock_fail_xfer) return ESP_FAIL;
    const uint8_t *tx = (const uint8_t *)t->tx_buffer;
    uint8_t *rx = (uint8_t *)t->rx_buffer;
    size_t bytes = t->length / 8U;
    s_last_tx_reg = tx[0];
    if (tx[0] & 0x80U) {
        uint8_t reg = (uint8_t)(tx[0] & 0x7FU);
        assert(rx != NULL);
        rx[0] = 0x00U;
        for (size_t i = 1U; i < bytes; i++) {
            rx[i] = s_mock_regs[(uint8_t)(reg + (i - 1U))];
        }
    } else {
        uint8_t reg = (uint8_t)(tx[0] & 0x7FU);
        if (bytes >= 2U) {
            s_mock_regs[reg] = tx[1];
            if (reg == 0x7EU && tx[1] == 0x11U) {
                s_mock_regs[0x03U] = (uint8_t)((s_mock_regs[0x03U] & ~0x30U) | 0x10U);
            } else if (reg == 0x7EU && tx[1] == 0x15U) {
                s_mock_regs[0x03U] = (uint8_t)((s_mock_regs[0x03U] & ~0x0CU) | 0x04U);
            }
        }
    }
    return ESP_OK;
}
void vTaskDelay(TickType_t ticks) { (void)ticks; }
int64_t esp_timer_get_time(void) { return s_mock_time_us; }
const char *esp_err_to_name(esp_err_t code) { (void)code; return "ERR"; }

#include "../components/blackbox_imu_spi/bb_bmi160_spi.c"

static void reset_mock(void)
{
    memset(s_mock_regs, 0, sizeof(s_mock_regs));
    s_mock_regs[0x00U] = 0xD1U; /* CHIP_ID */
    s_mock_bus_inited = false;
    s_mock_dev_added = false;
    s_mock_fail_xfer = false;
    s_mock_time_us = 1000000LL;
}

int main(void)
{
    /* 1. Invalid config args */
    assert(bb_bmi160_init(NULL) == ESP_ERR_INVALID_ARG);
    bb_bmi160_config_t cfg = BB_BMI160_CONFIG_DEFAULT();
    assert(bb_bmi160_init(&cfg) == ESP_ERR_INVALID_ARG); /* GPIO_NUM_NC */

    /* 2. Valid Trialdy proposed pinout init + CHIP_ID + PMU_STATUS */
    reset_mock();
    cfg.mosi_io_num = 5;
    cfg.miso_io_num = 7;
    cfg.sclk_io_num = 6;
    cfg.cs_io_num   = 4;
    assert(bb_bmi160_init(&cfg) == ESP_OK);
    assert(s_mock_bus_inited && s_mock_dev_added);
    assert(s_mock_regs[0x40U] == 0x28U);
    assert(s_mock_regs[0x41U] == BB_BMI160_ACCEL_RANGE_16G);
    assert(s_mock_regs[0x42U] == 0x28U);
    assert(s_mock_regs[0x43U] == BB_BMI160_GYRO_RANGE_2000DPS);

    /* 3. Signed raw data + mg/mdps scaling + SPI read framing */
    int16_t raw_vals[6] = { 16384, -16384, 0, 2048, -2048, 0 };
    memcpy(&s_mock_regs[0x0CU], raw_vals, 12U);
    bb_bmi160_sample_t sample;
    assert(bb_bmi160_read_sample(&sample) == ESP_OK);
    assert(s_last_tx_reg == (0x0CU | 0x80U));
    assert(sample.gyro_x_mdps == 1000000);
    assert(sample.gyro_y_mdps == -1000000);
    assert(sample.gyro_z_mdps == 0);
    assert(sample.accel_x_mg == 1000);
    assert(sample.accel_y_mg == -1000);
    assert(sample.accel_z_mg == 0);
    assert(sample.timestamp_us == 1000000LL);

    /* 4. Self-test */
    assert(bb_bmi160_self_test() == ESP_OK);

    /* 5. Timestamp < 0 and SPI read failure */
    s_mock_time_us = -1LL;
    assert(bb_bmi160_read_sample(&sample) == ESP_ERR_INVALID_STATE);
    s_mock_time_us = 2000000LL;
    s_mock_fail_xfer = true;
    assert(bb_bmi160_read_sample(&sample) == ESP_FAIL);
    s_mock_fail_xfer = false;

    /* 6. Deinit & cleanup */
    assert(bb_bmi160_deinit() == ESP_OK);
    assert(!s_mock_bus_inited && !s_mock_dev_added);

    /* 7. Wrong CHIP_ID rollback */
    reset_mock();
    s_mock_regs[0x00U] = 0xE5U; /* ADXL345 ID */
    assert(bb_bmi160_init(&cfg) == ESP_ERR_NOT_FOUND);
    assert(!s_mock_bus_inited && !s_mock_dev_added);

    printf("BMI160 SPI host tests: 7/7 PASS\n");
    return 0;
}
