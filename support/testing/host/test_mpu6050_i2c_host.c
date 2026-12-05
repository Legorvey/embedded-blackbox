#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "blackbox_imu_i2c.h"
#include "bb_mpu6050_acq.h"

/* Mock state */
static uint8_t s_mock_regs[256];
static bool s_mock_bus_inited = false;
static bool s_mock_dev_added = false;
static bool s_mock_fail_xfer = false;
static esp_err_t s_mock_xfer_err = ESP_FAIL;
static int s_last_timeout_ms = -1;
static int64_t s_mock_time_us = 1000000LL;
static int64_t s_mock_step_us = 0LL;

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *bus_config,
                             i2c_master_bus_handle_t *ret_bus_handle)
{
    (void)bus_config;
    if (s_mock_bus_inited) {
        return ESP_ERR_INVALID_STATE;
    }
    s_mock_bus_inited = true;
    *ret_bus_handle = (i2c_master_bus_handle_t)0xA001;
    return ESP_OK;
}

esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t bus_handle)
{
    (void)bus_handle;
    s_mock_bus_inited = false;
    return ESP_OK;
}

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus_handle,
                                    const i2c_device_config_t *dev_config,
                                    i2c_master_dev_handle_t *ret_handle)
{
    (void)bus_handle;
    (void)dev_config;
    s_mock_dev_added = true;
    *ret_handle = (i2c_master_dev_handle_t)0xA002;
    return ESP_OK;
}

esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t handle)
{
    (void)handle;
    s_mock_dev_added = false;
    return ESP_OK;
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t i2c_dev,
                              const uint8_t *write_buffer,
                              size_t write_size,
                              int xfer_timeout_ms)
{
    (void)i2c_dev;
    s_last_timeout_ms = xfer_timeout_ms;
    if (s_mock_fail_xfer) {
        return s_mock_xfer_err;
    }
    if (write_size >= 2U) {
        s_mock_regs[write_buffer[0]] = write_buffer[1];
    }
    return ESP_OK;
}

esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t i2c_dev,
                                      const uint8_t *write_buffer,
                                      size_t write_size,
                                      uint8_t *read_buffer,
                                      size_t read_size,
                                      int xfer_timeout_ms)
{
    (void)i2c_dev;
    (void)write_size;
    s_last_timeout_ms = xfer_timeout_ms;
    if (s_mock_fail_xfer) {
        return s_mock_xfer_err;
    }
    uint8_t start_reg = write_buffer[0];
    for (size_t i = 0U; i < read_size; i++) {
        read_buffer[i] = s_mock_regs[(uint8_t)(start_reg + i)];
    }
    return ESP_OK;
}

void vTaskDelay(TickType_t ticks) { (void)ticks; }
int64_t esp_timer_get_time(void)
{
    int64_t now = s_mock_time_us;
    s_mock_time_us += s_mock_step_us;
    return now;
}
const char *esp_err_to_name(esp_err_t code) { (void)code; return "ERR"; }

#include "../components/blackbox_imu_i2c/blackbox_imu_i2c.c"

static void reset_mock(void)
{
    memset(s_mock_regs, 0, sizeof(s_mock_regs));
    s_mock_regs[0x75U] = 0x68U; /* WHO_AM_I */
    s_mock_bus_inited = false;
    s_mock_dev_added = false;
    s_mock_fail_xfer = false;
    s_mock_xfer_err = ESP_FAIL;
    s_last_timeout_ms = -1;
    s_mock_time_us = 1000000LL;
    s_mock_step_us = 0LL;
}

/* Acquisition step test seams */
static bb_sample_msg_t s_fake_queue_buf[4];
static size_t s_fake_queue_count = 0U;
static size_t s_fake_queue_cap = 4U;

static bool fake_enqueue(bb_queue_handle_t q, const bb_sample_msg_t *msg)
{
    (void)q;
    if (s_fake_queue_count >= s_fake_queue_cap) {
        return false;
    }
    s_fake_queue_buf[s_fake_queue_count++] = *msg;
    return true;
}

static int64_t fake_time_us(void)
{
    int64_t now = s_mock_time_us;
    s_mock_time_us += s_mock_step_us;
    return now;
}

static esp_err_t s_acq_read_err = ESP_OK;
static bb_mpu6050_sample_t s_acq_next_sample;

static esp_err_t fake_read_sample(bb_mpu6050_sample_t *out)
{
    if (s_acq_read_err != ESP_OK) {
        /* Deliberately write garbage before returning error to ensure caller ignores it */
        out->timestamp_us = 999999LL;
        out->accel_x_mg = 7777;
        return s_acq_read_err;
    }
    *out = s_acq_next_sample;
    return ESP_OK;
}

int main(void)
{
    /* 1. Invalid args & strict WHO_AM_I == 0x68 (rejects 0x75 / 0x71) */
    reset_mock();
    assert(bb_mpu6050_init(NULL) == ESP_ERR_INVALID_ARG);
    assert(!bb_mpu6050_is_initialized());

    bb_mpu6050_config_t cfg = BB_MPU6050_CONFIG_DEFAULT();
    cfg.sda_io_num = 17;
    cfg.scl_io_num = 18;
    cfg.scl_speed_hz = 100000;
    cfg.io_timeout_ms = 10U;

    s_mock_regs[0x75U] = 0x75U; /* Unreconciled Trialdy variant */
    assert(bb_mpu6050_init(&cfg) == ESP_ERR_NOT_FOUND);
    assert(!s_mock_bus_inited && !s_mock_dev_added && !bb_mpu6050_is_initialized());

    s_mock_regs[0x75U] = 0x71U; /* MPU9250 */
    assert(bb_mpu6050_init(&cfg) == ESP_ERR_NOT_FOUND);
    assert(!s_mock_bus_inited && !s_mock_dev_added);

    cfg.io_timeout_ms = BB_MPU6050_MAX_I2C_TIMEOUT_MS + 1U;
    s_mock_regs[0x75U] = 0x68U;
    assert(bb_mpu6050_init(&cfg) == ESP_ERR_INVALID_ARG);

    /* 2. Valid init & bounded timeout <= 10 ms */
    reset_mock();
    cfg.io_timeout_ms = 10U;
    assert(bb_mpu6050_init(&cfg) == ESP_OK);
    assert(bb_mpu6050_is_initialized());
    assert(s_last_timeout_ms == 10);
    assert(bb_mpu6050_set_io_timeout_ms(0U) == ESP_ERR_INVALID_ARG);
    assert(bb_mpu6050_set_io_timeout_ms(8U) == ESP_OK);

    /* 3. 14-byte burst read (signed accel/gyro/temp) + error propagation */
    /* ACCEL_X=4096 (+1000mg), ACCEL_Y=-4096 (-1000mg), ACCEL_Z=0, TEMP=0 (36.53C), GYRO_X=655 (+10000mdps), GYRO_Y=-655 (-10000mdps), GYRO_Z=0 */
    uint8_t burst[14] = {
        0x10, 0x00, 0xF0, 0x00, 0x00, 0x00,
        0x00, 0x00,
        0x02, 0x8F, 0xFD, 0x71, 0x00, 0x00
    };
    memcpy(&s_mock_regs[0x3BU], burst, sizeof(burst));
    bb_mpu6050_sample_t sample;
    assert(bb_mpu6050_read_sample(&sample) == ESP_OK);
    assert(s_last_timeout_ms == 8);
    assert(sample.accel_x_mg == 1000 && sample.accel_y_mg == -1000 && sample.accel_z_mg == 0);
    assert(sample.gyro_x_mdps == 10000 && sample.gyro_y_mdps == -10000 && sample.gyro_z_mdps == 0);
    assert(sample.temp_c_x100 == 3653);

    s_mock_time_us = -1LL;
    assert(bb_mpu6050_read_sample(&sample) == ESP_ERR_INVALID_STATE);
    s_mock_time_us = 1000000LL;
    s_mock_fail_xfer = true;
    s_mock_xfer_err = ESP_ERR_TIMEOUT;
    assert(bb_mpu6050_read_sample(&sample) == ESP_ERR_TIMEOUT);
    s_mock_fail_xfer = false;

    /* 4. Message construction: valid vs failed read (no stale data) */
    bb_sample_msg_t msg;
    memset(&msg, 0xAA, sizeof(msg));
    bb_mpu6050_acq_build_sample_msg(&sample, ESP_OK, 555ULL,
                                    BB_SENSOR_0, 1U, &msg);
    assert(msg.core_sensor == BB_SENSOR_0 && msg.storage_sensor_id == 1U);
    assert(msg.valid == 1U);
    assert(msg.flags == (BB_SAMPLE_FLAG_ACCEL_VALID | BB_SAMPLE_FLAG_GYRO_VALID | BB_SAMPLE_FLAG_TEMP_VALID));
    assert(msg.accel_mg[0] == 1000 && msg.gyro_mdps[1] == -10000);
    assert(msg.temp_c_x100 == 3653 && msg.read_err == ESP_OK);

    /* Failed read overwrites prior valid struct cleanly */
    bb_mpu6050_acq_build_sample_msg(&sample, ESP_ERR_TIMEOUT, 777ULL,
                                    BB_SENSOR_0, 1U, &msg);
    assert(msg.valid == 0U);
    assert(msg.flags == BB_SAMPLE_FLAG_READ_ERR);
    assert(msg.acq_timestamp_us == 777ULL);
    assert(msg.read_err == ESP_ERR_TIMEOUT);
    assert(msg.accel_mg[0] == 0 && msg.accel_mg[1] == 0 && msg.accel_mg[2] == 0);
    assert(msg.gyro_mdps[0] == 0 && msg.gyro_mdps[1] == 0 && msg.gyro_mdps[2] == 0);
    assert(msg.temp_c_x100 == 0);

    /* 5. Acquisition step: valid, read error, queue drop, stats, duration */
    bb_sched_epoch_t epoch = { .epoch_ticks = 100U, .epoch_us = 100000ULL, .valid = 1U };
    int dummy_q = 1;
    bb_imu_acq_task_config_t acq_cfg = {
        .sample_queue = (bb_queue_handle_t)&dummy_q,
        .core_sensor = BB_SENSOR_0,
        .storage_sensor_id = 1U,
        .core_id = 1,
        .priority = 8U,
        .stack_bytes = 3072U,
        .period_ms = 10U,
        .phase_offset_ms = 0U,
        .io_timeout_ms = 10U,
        .epoch = epoch
    };
    assert(bb_mpu6050_acq_validate_config(&acq_cfg) == ESP_OK);

    bb_imu_acq_stats_t stats;
    memset(&stats, 0, sizeof(stats));
    s_fake_queue_count = 0U;
    s_fake_queue_cap = 2U;
    s_mock_time_us = 2000000LL;
    s_mock_step_us = 1500LL; /* 1.5 ms simulated I2C read */
    s_acq_read_err = ESP_OK;
    s_acq_next_sample = sample;

    bb_mpu6050_acq_step(&acq_cfg, fake_read_sample, fake_enqueue, fake_time_us, &stats);
    assert(stats.read_attempts == 1ULL && stats.read_ok == 1ULL);
    assert(stats.samples_sent == 1ULL && stats.queue_drops == 0U);
    assert(stats.read_errors == 0U && stats.max_read_us == 1500U);

    s_mock_step_us = 2200LL;
    s_acq_read_err = ESP_ERR_TIMEOUT;
    bb_mpu6050_acq_step(&acq_cfg, fake_read_sample, fake_enqueue, fake_time_us, &stats);
    assert(stats.read_attempts == 2ULL && stats.read_ok == 1ULL);
    assert(stats.read_errors == 1U && stats.samples_sent == 2ULL);
    assert(stats.max_read_us == 2200U);
    assert(s_fake_queue_buf[1].valid == 0U && s_fake_queue_buf[1].read_err == ESP_ERR_TIMEOUT);

    /* Queue full -> drop */
    s_acq_read_err = ESP_OK;
    bb_mpu6050_acq_step(&acq_cfg, fake_read_sample, fake_enqueue, fake_time_us, &stats);
    assert(stats.read_attempts == 3ULL && stats.read_ok == 2ULL);
    assert(stats.samples_sent == 2ULL && stats.queue_drops == 1U);

    /* 6. Config validation edge cases */
    bb_imu_acq_task_config_t bad = acq_cfg;
    bad.epoch.valid = 0U;
    assert(bb_mpu6050_acq_validate_config(&bad) == ESP_ERR_INVALID_ARG);
    bad = acq_cfg; bad.io_timeout_ms = 11U;
    assert(bb_mpu6050_acq_validate_config(&bad) == ESP_ERR_INVALID_ARG);
    bad = acq_cfg; bad.phase_offset_ms = 10U;
    assert(bb_mpu6050_acq_validate_config(&bad) == ESP_ERR_INVALID_ARG);
    bad = acq_cfg; bad.sample_queue = NULL;
    assert(bb_mpu6050_acq_validate_config(&bad) == ESP_ERR_INVALID_ARG);

    /* 7. Deinit & cleanup */
    assert(bb_mpu6050_deinit() == ESP_OK);
    assert(!s_mock_bus_inited && !s_mock_dev_added && !bb_mpu6050_is_initialized());

    printf("MPU6050 I2C host tests: 7/7 PASS\n");
    return 0;
}
