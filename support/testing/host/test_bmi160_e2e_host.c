#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "blackbox_core.h"
#include "blackbox_storage.h"

/*
 * End-to-end host regression test:
 * Verifies that BMI160 SPI samples (mapped to BB_SENSOR_BMI160_SPI = 3)
 * pass through canonical blackbox_core (validation, trigger detection, ring
 * buffer capture) and canonical blackbox_storage (CSV serialization, CRC32
 * computation, and CRC32/CSV verification), while preserving historical
 * ADXL345 (sensor_id = 2) compatibility.
 */

static uint8_t map_core_sensor_to_storage(bb_core_sensor_id_t sensor)
{
    if (sensor == BB_SENSOR_0) {
        return (uint8_t)BB_SENSOR_MPU6050_I2C;
    }
    if (sensor == BB_SENSOR_1) {
        return (uint8_t)BB_SENSOR_BMI160_SPI;
    }
    return (uint8_t)BB_SENSOR_NONE;
}

int main(void)
{
    /* 1. Initialize Core with small capture window for deterministic test */
    static uint8_t history_mem[32U * sizeof(bb_sample_t)];
    static bb_sample_t event_mem[16U];
    bb_core_t core;
    memset(&core, 0, sizeof(core));

    bb_config_t cfg = {
        .trigger_sensor = BB_SENSOR_1,
        .high_mg        = 1500,
        .low_mg         = 1200,
        .streak         = 2U,
        .pre_count      = 2U,
        .post_count     = 2U,
        .max_post_us    = 5000000ULL
    };
    assert(bb_core_init(&core, &cfg, history_mem, (uint32_t)sizeof(history_mem),
                        event_mem, 16U) == BB_OK);

    /* 2. Feed pre-trigger MPU6050 (BB_SENSOR_0) and BMI160 (BB_SENSOR_1) samples */
    bb_sample_t s0 = { .sensor = BB_SENSOR_0, .valid = 1U, .timestamp_us = 1000000ULL, .accel_mg = { 10, -20, 1000 } };
    bb_sample_t s1 = { .sensor = BB_SENSOR_1, .valid = 1U, .timestamp_us = 1010000ULL, .accel_mg = { -150, 250, 980 } };
    assert(bb_ingest(&core, &s0) == BB_OK);
    assert(bb_ingest(&core, &s1) == BB_OK);

    /* 3. Trigger on BMI160 (2 consecutive samples >= 1500 mg) */
    bb_sample_t t1 = { .sensor = BB_SENSOR_1, .valid = 1U, .timestamp_us = 1020000ULL, .accel_mg = { 1800, -300, 990 } };
    bb_sample_t t2 = { .sensor = BB_SENSOR_1, .valid = 1U, .timestamp_us = 1030000ULL, .accel_mg = { 2100, -400, 1010 } };
    assert(bb_ingest(&core, &t1) == BB_OK);
    assert(bb_ingest(&core, &t2) == BB_OK);

    /* 4. Post-trigger BMI160 & MPU6050 samples */
    bb_sample_t p1 = { .sensor = BB_SENSOR_1, .valid = 1U, .timestamp_us = 1040000ULL, .accel_mg = { -500, 120, 995 } };
    bb_sample_t p2 = { .sensor = BB_SENSOR_0, .valid = 1U, .timestamp_us = 1050000ULL, .accel_mg = { 15, -10, 1002 } };
    assert(bb_ingest(&core, &p1) == BB_OK);
    assert(bb_ingest(&core, &p2) == BB_OK);

    bb_job_t job;
    assert(bb_take_event(&core, &job) == BB_OK);
    assert(job.count > 0U && job.count <= 16U);

    /* 5. Convert to storage records and save via canonical blackbox_storage */
    bb_storage_sample_t storage_recs[16];
    bool saw_bmi160 = false;
    bool saw_signed_bmi160 = false;
    for (uint32_t i = 0U; i < job.count; i++) {
        int64_t diff_us = (int64_t)job.samples[i].timestamp_us - (int64_t)job.trigger_timestamp_us;
        storage_recs[i].timestamp_us = job.samples[i].timestamp_us;
        storage_recs[i].offset_ms    = (int32_t)(diff_us / 1000LL);
        storage_recs[i].sensor_id    = map_core_sensor_to_storage(job.samples[i].sensor);
        storage_recs[i].accel_x_mg   = job.samples[i].accel_mg[0];
        storage_recs[i].accel_y_mg   = job.samples[i].accel_mg[1];
        storage_recs[i].accel_z_mg   = job.samples[i].accel_mg[2];
        storage_recs[i].gyro_x_mdps  = 0;
        storage_recs[i].gyro_y_mdps  = 0;
        storage_recs[i].gyro_z_mdps  = 0;
        if (storage_recs[i].sensor_id == (uint8_t)BB_SENSOR_BMI160_SPI) {
            saw_bmi160 = true;
            if (storage_recs[i].accel_x_mg < 0) {
                saw_signed_bmi160 = true;
            }
        }
    }
    assert(saw_bmi160 && saw_signed_bmi160);

    bb_storage_config_t scfg = {
        .mount_point            = "/sdcard",
        .host_id                = 1,
        .gpio_mosi              = 11,
        .gpio_miso              = 13,
        .gpio_sclk              = 12,
        .gpio_cs                = 10,
        .max_open_files         = 4U,
        .max_freq_khz           = 10000U,
        .format_if_mount_failed = false
    };
    assert(bb_storage_init(&scfg) == ESP_OK);

    size_t post_samples = (job.count > (job.pre_count + 1U))
                        ? (size_t)(job.count - job.pre_count - 1U) : 0U;
    bb_event_record_t record = {
        .format_version       = BB_STORAGE_FORMAT_VERSION,
        .sample_rate_hz       = 100U,
        .event_id             = 1U,
        .trigger_timestamp_us = job.trigger_timestamp_us,
        .flags                = (uint32_t)BB_EVENT_FLAG_TRIG_SPI,
        .pre_event_samples    = (size_t)job.pre_count,
        .post_event_samples   = post_samples,
        .sample_count         = (size_t)job.count,
        .samples              = storage_recs
    };
    char final_path[BB_STORAGE_MAX_PATH_LEN];
    assert(bb_storage_write_event(&record, final_path, sizeof(final_path)) == ESP_OK);
    assert(bb_complete(&core, job.token, BB_COMPLETE_OK) == BB_OK);

    /* 6. Verify CRC32 and CSV integrity via canonical blackbox_storage */
    assert(bb_storage_verify_event_file(final_path, 1U, (size_t)job.count) == ESP_OK);

    /* 7. Verify historical ADXL345 (sensor_id = 2) remains accepted */
    bb_storage_sample_t adxl_rec = {
        .timestamp_us = 2000000ULL,
        .offset_ms    = 0,
        .sensor_id    = (uint8_t)BB_SENSOR_ADXL345_SPI,
        .accel_x_mg   = 2450,
        .accel_y_mg   = -310,
        .accel_z_mg   = 1020,
        .gyro_x_mdps  = 0,
        .gyro_y_mdps  = 0,
        .gyro_z_mdps  = 0
    };
    bb_event_record_t adxl_ev = {
        .format_version       = BB_STORAGE_FORMAT_VERSION,
        .sample_rate_hz       = 100U,
        .event_id             = 99U,
        .trigger_timestamp_us = 2000000ULL,
        .flags                = (uint32_t)BB_EVENT_FLAG_TRIG_SPI,
        .pre_event_samples    = 0U,
        .post_event_samples   = 0U,
        .sample_count         = 1U,
        .samples              = &adxl_rec
    };
    char adxl_path[BB_STORAGE_MAX_PATH_LEN];
    assert(bb_storage_write_event(&adxl_ev, adxl_path, sizeof(adxl_path)) == ESP_OK);
    assert(bb_storage_verify_event_file(adxl_path, 99U, 1U) == ESP_OK);

    bb_storage_deinit();
    printf("[PASS] BMI160 Core->Storage E2E + ADXL345 backward-compat verified (count=%u)\n",
           (unsigned)job.count);
    return 0;
}
