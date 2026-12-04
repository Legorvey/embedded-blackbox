#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "blackbox_contracts.h"
#include "blackbox_storage.h"

int main(void)
{
    /* 1. Verify bb_sample_msg_t size, alignment, and 6-axis preservation */
    assert(sizeof(bb_sample_msg_t) == 48U);
    assert(offsetof(bb_sample_msg_t, acq_timestamp_us) == 8U);
    assert(offsetof(bb_sample_msg_t, accel_mg) == 16U);
    assert(offsetof(bb_sample_msg_t, gyro_mdps) == 28U);
    assert(offsetof(bb_sample_msg_t, read_err) == 40U);
    assert(offsetof(bb_sample_msg_t, temp_c_x100) == 44U);

    bb_sample_msg_t msg;
    memset(&msg, 0, sizeof(msg));
    msg.core_sensor = BB_SENSOR_1;
    msg.storage_sensor_id = (uint8_t)BB_SENSOR_BMI160_SPI;
    msg.valid = 1U;
    msg.flags = (uint8_t)(BB_SAMPLE_FLAG_ACCEL_VALID | BB_SAMPLE_FLAG_GYRO_VALID);
    msg.acq_timestamp_us = 123456ULL;
    msg.accel_mg[2] = 1008;
    msg.gyro_mdps[0] = -2500;
    assert(msg.storage_sensor_id == 3U);
    assert((msg.flags & BB_SAMPLE_FLAG_GYRO_VALID) != 0U);

    /* 2. Preserve historical Storage sensor IDs */
    assert(BB_SENSOR_MPU6050_I2C == 1);
    assert(BB_SENSOR_ADXL345_SPI == 2);
    assert(BB_SENSOR_BMI160_SPI == 3);

    /* 3. Verify queue depths */
    assert(BB_CONTRACT_SAMPLE_QUEUE_DEPTH == 32U);
    assert(BB_CONTRACT_WRITE_REQ_QUEUE_DEPTH == 1U);
    assert(BB_CONTRACT_WRITE_DONE_QUEUE_DEPTH == 1U);

    /* 4. Verify write request / completion round-trip fields */
    bb_sample_t dummy_samples[2];
    memset(dummy_samples, 0, sizeof(dummy_samples));

    bb_write_req_t req = {
        .job = {
            .samples = dummy_samples,
            .count = 2U,
            .pre_count = 1U,
            .trigger_index = 1U,
            .trigger_timestamp_us = 200000ULL,
            .first_timestamp_us = 190000ULL,
            .last_timestamp_us = 200000ULL,
            .token = 42ULL,
            .early_history = 1U,
            .timed_out = 0U
        },
        .event_id = 1U,
        .event_flags = (uint32_t)BB_EVENT_FLAG_TRIG_I2C,
        .sample_rate_hz = 100U,
        .sensor0_storage_id = (uint8_t)BB_SENSOR_MPU6050_I2C,
        .sensor1_storage_id = (uint8_t)BB_SENSOR_BMI160_SPI
    };
    assert(req.job.token == 42ULL);
    assert(req.sensor1_storage_id == 3U);

    bb_write_done_t done = {
        .token = req.job.token,
        .result = BB_COMPLETE_OK,
        .storage_err = ESP_OK,
        .write_duration_ms = 101U
    };
    assert(done.token == 42ULL);
    assert(done.result == BB_COMPLETE_OK);
    assert(done.write_duration_ms == 101U);

    /* 5. Verify common scheduling epoch and task config structs */
    bb_sched_epoch_t epoch = {
        .epoch_ticks = 1000U,
        .epoch_us = 1000000ULL,
        .valid = 1U
    };
    bb_imu_acq_task_config_t bmi_cfg = {
        .sample_queue = NULL,
        .core_sensor = BB_SENSOR_1,
        .storage_sensor_id = (uint8_t)BB_SENSOR_BMI160_SPI,
        .core_id = 1,
        .priority = 9U,
        .stack_bytes = 3072U,
        .period_ms = 10U,
        .phase_offset_ms = 5U,
        .io_timeout_ms = 10U,
        .epoch = epoch
    };
    assert(bmi_cfg.epoch.valid == 1U);
    assert(bmi_cfg.phase_offset_ms == 5U);

    printf("[PASS] test_contracts_host: all contract checks passed.\n");
    return 0;
}
