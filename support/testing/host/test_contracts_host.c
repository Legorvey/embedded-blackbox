#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "blackbox_contracts.h"
#include "blackbox_storage.h"
#include "blackbox_storage_writer.h"

typedef struct {
    int64_t next_deltas_us[8];
    size_t  idx;
    size_t  count;
    int64_t current_us;
} contracts_fake_clock_t;

static int64_t contracts_fake_now_us(void *ctx)
{
    contracts_fake_clock_t *clk = (contracts_fake_clock_t *)ctx;
    if (clk->idx < clk->count) {
        clk->current_us += clk->next_deltas_us[clk->idx++];
    }
    return clk->current_us;
}

int main(void)
{
    /* 1. Verify bb_sample_msg_t and bb_sample_t size, alignment, and 6-axis preservation */
    assert(sizeof(bb_sample_t) == 40U);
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

    /* 5b. Verify shared epoch tick conversion, phase alignment, and overrun resync */
    uint32_t ticks = 0U;
    assert(bb_sched_ms_to_ticks(10U, 1000U, &ticks) && ticks == 10U);
    assert(bb_sched_ms_to_ticks(5U, 1000U, &ticks) && ticks == 5U);
    assert(bb_sched_ms_to_ticks(0U, 1000U, &ticks) && ticks == 0U);
    assert(!bb_sched_ms_to_ticks(5U, 100U, &ticks)); /* 5 ms not exact at 100 Hz */
    assert(!bb_sched_ms_to_ticks(10U, 0U, &ticks));

    /* Shared epoch = 1000, MPU phase = 0, BMI phase = 5, period = 10 */
    assert(bb_sched_compute_first_wake(1000U, 0U, 10U, 1000U) == 1010U);
    assert(bb_sched_compute_first_wake(1000U, 5U, 10U, 1000U) == 1005U);
    assert(bb_sched_compute_first_wake(1000U, 5U, 10U, 1002U) == 1005U);
    assert(bb_sched_compute_first_wake(1000U, 5U, 10U, 1012U) == 1015U);
    /* Tick wrap-around across UINT32_MAX */
    assert(bb_sched_compute_first_wake(0xFFFFFFFCU, 5U, 10U, 0xFFFFFFFCU) == 1U);

    /* Overrun resync: on-time vs 1-period vs multi-period overrun */
    uint32_t lw = 1005U;
    uint32_t missed = 99U;
    assert(!bb_sched_advance_on_overrun(&lw, 10U, 1014U, &missed) && missed == 0U && lw == 1005U);
    assert(bb_sched_advance_on_overrun(&lw, 10U, 1015U, &missed) && missed == 1U && lw == 1015U);
    assert(bb_sched_advance_on_overrun(&lw, 10U, 1047U, &missed) && missed == 3U && lw == 1045U);

    bb_imu_acq_stats_t acq_stats;
    memset(&acq_stats, 0, sizeof(acq_stats));
    acq_stats.read_attempts = 10ULL;
    acq_stats.read_ok = 9ULL;
    acq_stats.missed_deadlines = 1U;
    assert(acq_stats.read_attempts == 10ULL && acq_stats.missed_deadlines == 1U);

    /* 6. Verify Storage writer request conversion, 6-axis gyro, sensor IDs, timing, and fault handling */
    bb_sample_t core_samples[3] = {
        { .sensor = BB_SENSOR_0, .valid = 1U, .gyro_valid = 1U, .timestamp_us = 190000ULL,
          .accel_mg = { 10, -20, 1000 }, .gyro_mdps = { -15000, 2500, -750 } },
        { .sensor = BB_SENSOR_1, .valid = 1U, .gyro_valid = 1U, .timestamp_us = 200000ULL,
          .accel_mg = { 2100, -100, 980 }, .gyro_mdps = { 82000, -41000, 1250 } },
        { .sensor = BB_SENSOR_1, .valid = 1U, .gyro_valid = 0U, .timestamp_us = 210000ULL,
          .accel_mg = { -450, 90, 1005 }, .gyro_mdps = { 999, 999, 999 } }
    };
    bb_storage_sample_t scratch[4];
    bb_event_record_t rec;
    bb_write_req_t wreq = {
        .job = {
            .samples = core_samples,
            .count = 3U,
            .pre_count = 1U,
            .trigger_index = 1U,
            .trigger_timestamp_us = 200000ULL,
            .first_timestamp_us = 190000ULL,
            .last_timestamp_us = 210000ULL,
            .token = 77ULL,
            .early_history = 0U,
            .timed_out = 0U
        },
        .event_id = 10U,
        .event_flags = (uint32_t)BB_EVENT_FLAG_TRIG_SPI,
        .sample_rate_hz = 100U,
        .sensor0_storage_id = (uint8_t)BB_SENSOR_MPU6050_I2C,
        .sensor1_storage_id = (uint8_t)BB_SENSOR_BMI160_SPI
    };

    assert(bb_storage_writer_convert_request(&wreq, scratch, 4U, &rec) == ESP_OK);
    assert(rec.event_id == 10U);
    assert(rec.sample_rate_hz == 100U);
    assert(rec.flags == (uint32_t)BB_EVENT_FLAG_TRIG_SPI);
    assert(rec.pre_event_samples == 1U);
    assert(rec.post_event_samples == 1U);
    assert(rec.sample_count == 3U);
    assert(scratch[0].sensor_id == 1U && scratch[0].offset_ms == -10);
    assert(scratch[1].sensor_id == 3U && scratch[1].offset_ms == 0);
    assert(scratch[2].sensor_id == 3U && scratch[2].offset_ms == 10);
    assert(scratch[1].accel_x_mg == 2100 && scratch[2].accel_x_mg == -450);
    assert(scratch[0].gyro_x_mdps == -15000 && scratch[0].gyro_y_mdps == 2500 && scratch[0].gyro_z_mdps == -750);
    assert(scratch[1].gyro_x_mdps == 82000 && scratch[1].gyro_y_mdps == -41000 && scratch[1].gyro_z_mdps == 1250);
    assert(scratch[2].gyro_x_mdps == 0 && scratch[2].gyro_y_mdps == 0 && scratch[2].gyro_z_mdps == 0);

    /* Preserve historical ADXL345 = 2 mapping */
    wreq.sensor1_storage_id = (uint8_t)BB_SENSOR_ADXL345_SPI;
    assert(bb_storage_writer_convert_request(&wreq, scratch, 4U, &rec) == ESP_OK);
    assert(scratch[1].sensor_id == 2U);

    /* Oversized request rejected cleanly */
    assert(bb_storage_writer_convert_request(&wreq, scratch, 2U, &rec) == ESP_ERR_INVALID_SIZE);

    /* End-to-end writer request processing with deterministic clock & fault injection */
    bb_storage_test_reset_faults();
    (void)bb_storage_deinit();
    remove("./build_test_contracts_sd/E000000A.CSV");
    remove("./build_test_contracts_sd/E000000B.CSV");
    bb_storage_config_t scfg = BB_STORAGE_CONFIG_DEFAULT();
    scfg.mount_point = "./build_test_contracts_sd";
    scfg.host_id = SPI2_HOST;
    scfg.gpio_mosi = 11;
    scfg.gpio_miso = 13;
    scfg.gpio_sclk = 12;
    scfg.gpio_cs   = 10;
    assert(bb_storage_init(&scfg) == ESP_OK);

    contracts_fake_clock_t clk;
    memset(&clk, 0, sizeof(clk));
    clk.current_us = 500000LL;
    clk.next_deltas_us[0] = 0LL; clk.next_deltas_us[1] = 64000LL; /* 64 ms */
    clk.next_deltas_us[2] = 0LL; clk.next_deltas_us[3] = 25000LL; /* 25 ms */
    clk.count = 4U;
    bb_storage_test_set_time_source(contracts_fake_now_us, &clk);

    bb_write_done_t wdone;
    char final_path[BB_STORAGE_MAX_PATH_LEN];
    wreq.sensor1_storage_id = (uint8_t)BB_SENSOR_BMI160_SPI;
    assert(bb_storage_writer_process_request(&wreq, scratch, 4U, &wdone,
                                             final_path, sizeof(final_path)) == ESP_OK);
    assert(wdone.token == 77ULL);
    assert(wdone.result == BB_COMPLETE_OK);
    assert(wdone.storage_err == ESP_OK);
    assert(wdone.write_duration_ms == 64U);

    bb_storage_stats_t sstats;
    assert(bb_storage_get_stats(&sstats) == ESP_OK);
    assert(sstats.last_write_duration_ms == 64U && sstats.max_write_duration_ms == 64U);

    /* Fault injection via process_request */
    bb_storage_test_faults_t faults;
    memset(&faults, 0, sizeof(faults));
    faults.mock_total_bytes = 16ULL * 1024ULL * 1024ULL;
    faults.mock_free_bytes  = 12ULL * 1024ULL * 1024ULL;
    faults.fail_fsync = true;
    bb_storage_test_set_faults(&faults);

    wreq.job.token = 78ULL;
    wreq.event_id = 11U;
    assert(bb_storage_writer_process_request(&wreq, scratch, 4U, &wdone,
                                             final_path, sizeof(final_path)) == ESP_FAIL);
    assert(wdone.token == 78ULL);
    assert(wdone.result == BB_COMPLETE_FAIL);
    assert(wdone.storage_err == ESP_FAIL);
    assert(wdone.write_duration_ms == 25U);
    assert(final_path[0] == '\0');

    /* Host stubs for task lifecycle */
    assert(bb_storage_writer_start(NULL) == ESP_ERR_NOT_SUPPORTED);
    assert(bb_storage_writer_is_running() == false);
    bb_storage_writer_stats_t wstats;
    assert(bb_storage_writer_get_stats(&wstats) == ESP_OK);

    assert(bb_storage_deinit() == ESP_OK);
    bb_storage_test_reset_faults();

    printf("[PASS] test_contracts_host: all contract checks passed.\n");
    return 0;
}
