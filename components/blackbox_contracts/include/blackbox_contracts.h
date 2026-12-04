/**
 * @file blackbox_contracts.h
 * @brief PROVISIONAL shared IPC contracts for the five-owner Black Box architecture.
 *
 * STATUS: PROVISIONAL until Trialdy's updated upstream source is reconciled.
 *
 * Design rules:
 * - Pure C11, host-compilable without ESP-IDF or FreeRTOS headers.
 * - Depends only on `blackbox_core` (no circular component dependencies).
 * - Preserves 6-axis motion data (acceleration in mg + angular velocity in mdps).
 * - Preserves historical Storage sensor IDs (1=MPU6050, 2=ADXL345, 3=BMI160).
 *   Note: `GOALS.md` Goal 4 mentions `sensor=1` and `sensor=2`; canonical Storage
 *   keeps `2=ADXL345` and `3=BMI160` pending upstream confirmation.
 */
#ifndef BLACKBOX_CONTRACTS_H
#define BLACKBOX_CONTRACTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "blackbox_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/** ABI-compatible opaque handle for FreeRTOS QueueHandle_t without FreeRTOS headers. */
typedef void *bb_queue_handle_t;

/** Queue depths (owned and created by app_main). */
#define BB_CONTRACT_SAMPLE_QUEUE_DEPTH      32U
#define BB_CONTRACT_WRITE_REQ_QUEUE_DEPTH   1U
#define BB_CONTRACT_WRITE_DONE_QUEUE_DEPTH  1U

/**
 * @brief Sample validity and fault bitmask for `bb_sample_msg_t.flags`.
 */
typedef enum {
    BB_SAMPLE_FLAG_NONE         = 0U,
    BB_SAMPLE_FLAG_ACCEL_VALID  = (1U << 0), /**< accel_mg[0..2] is valid */
    BB_SAMPLE_FLAG_GYRO_VALID   = (1U << 1), /**< gyro_mdps[0..2] is valid */
    BB_SAMPLE_FLAG_TEMP_VALID   = (1U << 2), /**< temp_c_x100 is valid */
    BB_SAMPLE_FLAG_READ_ERR     = (1U << 3)  /**< peripheral read failed (see read_err) */
} bb_sample_msg_flags_t;

/**
 * @brief Producer-to-Core sample message sent over `q_samples` (depth 32).
 *
 * Ownership & Lifecycle:
 * - Sent by value from `mpu_acq_task` and `bmi_acq_task` using non-blocking
 *   `xQueueSend(q_samples, &msg, 0)`. On queue full, producer drops the sample
 *   and increments its `queue_drops` counter.
 * - `acq_timestamp_us` is informational producer acquisition time only.
 *   `core_fsm_task` (Core 1, Prio 10) is the single monotonic clock authority and
 *   stamps `esp_timer_get_time()` at ingestion before calling `bb_ingest()`.
 * - Invalid samples (`valid == 0` or `BB_SAMPLE_FLAG_READ_ERR`) never trigger
 *   an event in `blackbox_core`.
 * - Preserves 6-axis motion data (`accel_mg` + `gyro_mdps`). Note that canonical
 *   `bb_sample_t` in `blackbox_core.h` currently retains `accel_mg[3]` only;
 *   extending `bb_sample_t` or side-channeling gyro is deferred until upstream
 *   reconciliation.
 */
typedef struct {
    bb_core_sensor_id_t core_sensor;   /**< BB_SENSOR_0 (I2C) or BB_SENSOR_1 (SPI) */
    uint8_t storage_sensor_id;         /**< Storage ID: 1=MPU6050, 2=ADXL345, 3=BMI160 */
    uint8_t valid;                     /**< 1 = acceleration usable; 0 = invalid/fault */
    uint8_t flags;                     /**< Bitmask of bb_sample_msg_flags_t */
    uint8_t reserved0;                 /**< Must be 0 */
    uint64_t acq_timestamp_us;         /**< Producer acquisition time (informational) */
    int32_t accel_mg[3];               /**< Linear acceleration in milli-g */
    int32_t gyro_mdps[3];              /**< Angular rate in milli-deg/s (0 if !GYRO_VALID) */
    int32_t read_err;                  /**< esp_err_t code (0 = ESP_OK) */
    int16_t temp_c_x100;               /**< Die temperature in 0.01 C (0 if !TEMP_VALID) */
    uint16_t reserved1;                /**< Must be 0 */
} bb_sample_msg_t;

_Static_assert(sizeof(bb_sample_msg_t) == 48U,
               "bb_sample_msg_t must remain 48 bytes (natural alignment)");

/**
 * @brief Core-to-Storage write request sent over `q_write_req` (depth 1).
 *
 * Ownership & Buffer Lifetime:
 * - `job.samples` points to `blackbox_core`'s static `event_buf`.
 * - Buffer remains immutable and leased to `storage_writer_task` from
 *   `bb_take_event()` until `core_fsm_task` receives `bb_write_done_t` and
 *   calls `bb_complete(core, done.token, done.result)`.
 * - If `xQueueSend(q_write_req, &req, 0)` fails, `core_fsm_task` must
 *   immediately call `bb_complete(core, req.job.token, BB_COMPLETE_FAIL)` and
 *   increment `write_req_drops`.
 */
typedef struct {
    bb_job_t job;                /**< Immutable Core event slice + uint64_t token */
    uint32_t event_id;           /**< Monotonic event ID (1 .. BB_STORAGE_MAX_EVENT_ID) */
    uint32_t event_flags;        /**< Bitmask of bb_event_flags_t (trigger source/flags) */
    uint16_t sample_rate_hz;     /**< Nominal capture rate in Hz (e.g. 100) */
    uint8_t sensor0_storage_id;  /**< Storage ID mapped from BB_SENSOR_0 */
    uint8_t sensor1_storage_id;  /**< Storage ID mapped from BB_SENSOR_1 */
} bb_write_req_t;

/**
 * @brief Storage-to-Core completion reply sent over `q_write_done` (depth 1).
 *
 * `core_fsm_task` polls `q_write_done` non-blocking (`timeout = 0`) and passes
 * `token` and `result` (`BB_COMPLETE_OK` / `BB_COMPLETE_FAIL`) to `bb_complete()`.
 */
typedef struct {
    uint64_t token;              /**< Exact leased job.token being completed */
    bb_completion_t result;      /**< BB_COMPLETE_OK or BB_COMPLETE_FAIL */
    int32_t storage_err;         /**< esp_err_t code from blackbox_storage (0 = ESP_OK) */
    uint32_t write_duration_ms;  /**< Measured SD write duration in milliseconds */
} bb_write_done_t;

#include "blackbox_task_contracts.h"

#ifdef __cplusplus
}
#endif

#endif /* BLACKBOX_CONTRACTS_H */
