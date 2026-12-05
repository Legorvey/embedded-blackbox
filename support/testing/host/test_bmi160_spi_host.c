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
#include "bb_bmi160_acq.h"

/* Mock state */
static uint8_t s_mock_regs[256];
static bool s_mock_bus_inited = false;
static bool s_mock_dev_added = false;
static bool s_mock_fail_xfer = false;
static int64_t s_mock_time_us = 1000000LL;
static int64_t s_mock_time_step_us = 0LL;
static uint8_t s_last_tx_reg = 0U;
static uint32_t s_drdy_delay_polls = 0U;
static uint32_t s_status_poll_count = 0U;
static uint8_t s_drdy_target_status = 0xC0U;
static uint32_t s_total_delay_ms = 0U;
static uint32_t s_max_single_delay_ms = 0U;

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
        if (reg == 0x1BU) {
            s_status_poll_count++;
            if (s_status_poll_count > s_drdy_delay_polls) {
                s_mock_regs[0x1BU] = s_drdy_target_status;
            }
        }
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
void vTaskDelay(TickType_t ticks)
{
    s_total_delay_ms += (uint32_t)ticks;
    if ((uint32_t)ticks > s_max_single_delay_ms) {
        s_max_single_delay_ms = (uint32_t)ticks;
    }
    s_mock_time_us += (int64_t)ticks * 1000LL;
}
int64_t esp_timer_get_time(void)
{
    int64_t now = s_mock_time_us;
    s_mock_time_us += s_mock_time_step_us;
    return now;
}
const char *esp_err_to_name(esp_err_t code) { (void)code; return "ERR"; }

#include "../components/blackbox_imu_spi/bb_bmi160_spi.c"

static void reset_mock(void)
{
    memset(s_mock_regs, 0, sizeof(s_mock_regs));
    s_mock_regs[0x00U] = 0xD1U; /* CHIP_ID */
    s_mock_regs[0x1BU] = 0xC0U; /* STATUS: DRDY_ACC | DRDY_GYR */
    s_mock_bus_inited = false;
    s_mock_dev_added = false;
    s_mock_fail_xfer = false;
    s_mock_time_us = 1000000LL;
    s_mock_time_step_us = 0LL;
    s_drdy_delay_polls = 0U;
    s_status_poll_count = 0U;
    s_drdy_target_status = 0xC0U;
    s_total_delay_ms = 0U;
    s_max_single_delay_ms = 0U;
}

/* Acquisition step test seams */
static bb_sample_msg_t s_bmi_q[4];
static size_t s_bmi_q_count = 0U;
static size_t s_bmi_q_cap = 4U;

static bool bmi_fake_enqueue(bb_queue_handle_t q, const bb_sample_msg_t *msg)
{
    (void)q;
    if (s_bmi_q_count >= s_bmi_q_cap) {
        return false;
    }
    s_bmi_q[s_bmi_q_count++] = *msg;
    return true;
}

static esp_err_t s_bmi_acq_err = ESP_OK;
static bb_bmi160_sample_t s_bmi_acq_sample;

static esp_err_t bmi_fake_read(bb_bmi160_sample_t *out)
{
    if (s_bmi_acq_err != ESP_OK) {
        out->timestamp_us = 888888LL;
        out->gyro_x_mdps = 12345;
        return s_bmi_acq_err;
    }
    *out = s_bmi_acq_sample;
    return ESP_OK;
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
    s_mock_time_us = 1000000LL;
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

    /* 8. >= 12 ms ODR settle + delayed STATUS DRDY success */
    reset_mock();
    s_mock_regs[0x1BU] = 0x00U;
    s_drdy_delay_polls = 3U; /* Ready on 4th poll */
    s_drdy_target_status = 0xC0U;
    assert(bb_bmi160_init(&cfg) == ESP_OK);
    assert(bb_bmi160_is_initialized());
    assert(s_status_poll_count == 4U);
    assert(s_total_delay_ms >= (1U + 5U + 1U + 5U + 85U + BB_BMI160_ODR_SETTLE_MS));
    assert(bb_bmi160_deinit() == ESP_OK);

    /* 9. First-data-ready timeout -> ESP_ERR_TIMEOUT + SPI rollback */
    reset_mock();
    s_mock_regs[0x1BU] = 0x80U; /* Accel DRDY only, gyro never ready */
    s_drdy_delay_polls = 1000U;
    assert(bb_bmi160_init(&cfg) == ESP_ERR_TIMEOUT);
    assert(!s_mock_bus_inited && !s_mock_dev_added && !bb_bmi160_is_initialized());

    /* 10. Stationary zero gyro & zero individual accel axes accepted */
    reset_mock();
    assert(bb_bmi160_init(&cfg) == ESP_OK);
    int16_t zero_gyro_raw[6] = { 0, 0, 0, 0, 0, 2048 }; /* gyro=(0,0,0), accel=(0,0,1000mg) */
    memcpy(&s_mock_regs[0x0CU], zero_gyro_raw, sizeof(zero_gyro_raw));
    assert(bb_bmi160_read_sample(&sample) == ESP_OK);
    assert(sample.gyro_x_mdps == 0 && sample.gyro_y_mdps == 0 && sample.gyro_z_mdps == 0);
    assert(sample.accel_x_mg == 0 && sample.accel_y_mg == 0 && sample.accel_z_mg == 1000);
    assert(bb_bmi160_deinit() == ESP_OK);

    /* 11. BMI160 acq message build + step (valid, zero gyro, error, queue drop, stats) */
    bb_sched_epoch_t epoch = { .epoch_ticks = 100U, .epoch_us = 100000ULL, .valid = 1U };
    int dummy_q = 1;
    bb_imu_acq_task_config_t acq_cfg = {
        .sample_queue = (bb_queue_handle_t)&dummy_q,
        .core_sensor = BB_SENSOR_1,
        .storage_sensor_id = 3U,
        .core_id = 1,
        .priority = 9U,
        .stack_bytes = 3072U,
        .period_ms = 10U,
        .phase_offset_ms = 5U,
        .io_timeout_ms = 2U,
        .epoch = epoch
    };
    assert(bb_bmi160_acq_validate_config(&acq_cfg) == ESP_OK);

    bb_imu_acq_stats_t stats;
    memset(&stats, 0, sizeof(stats));
    s_bmi_q_count = 0U;
    s_bmi_q_cap = 2U;
    s_mock_time_us = 3000000LL;
    s_mock_time_step_us = 250LL; /* 0.25 ms SPI read */
    s_bmi_acq_err = ESP_OK;
    s_bmi_acq_sample = sample;

    bb_bmi160_acq_step(&acq_cfg, bmi_fake_read, bmi_fake_enqueue, esp_timer_get_time, &stats);
    assert(stats.read_attempts == 1ULL && stats.read_ok == 1ULL && stats.samples_sent == 1ULL);
    assert(stats.max_read_us == 250U);
    assert(s_bmi_q[0].core_sensor == BB_SENSOR_1 && s_bmi_q[0].storage_sensor_id == 3U);
    assert(s_bmi_q[0].valid == 1U);
    assert(s_bmi_q[0].flags == (BB_SAMPLE_FLAG_ACCEL_VALID | BB_SAMPLE_FLAG_GYRO_VALID));
    assert(s_bmi_q[0].accel_mg[2] == 1000 && s_bmi_q[0].gyro_mdps[0] == 0);

    s_bmi_acq_err = ESP_FAIL;
    bb_bmi160_acq_step(&acq_cfg, bmi_fake_read, bmi_fake_enqueue, esp_timer_get_time, &stats);
    assert(stats.read_errors == 1U && stats.samples_sent == 2ULL);
    assert(s_bmi_q[1].valid == 0U && s_bmi_q[1].flags == BB_SAMPLE_FLAG_READ_ERR);
    assert(s_bmi_q[1].gyro_mdps[0] == 0 && s_bmi_q[1].accel_mg[2] == 0);

    s_bmi_acq_err = ESP_OK;
    bb_bmi160_acq_step(&acq_cfg, bmi_fake_read, bmi_fake_enqueue, esp_timer_get_time, &stats);
    assert(stats.queue_drops == 1U);

    /* 12. BMI160 acq config validation */
    bb_imu_acq_task_config_t bad = acq_cfg;
    bad.phase_offset_ms = 10U;
    assert(bb_bmi160_acq_validate_config(&bad) == ESP_ERR_INVALID_ARG);
    bad = acq_cfg; bad.epoch.valid = 0U;
    assert(bb_bmi160_acq_validate_config(&bad) == ESP_ERR_INVALID_ARG);

    printf("BMI160 SPI host tests: 12/12 PASS\n");
    return 0;
}
