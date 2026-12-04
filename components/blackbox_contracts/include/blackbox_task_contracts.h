/**
 * @file blackbox_task_contracts.h
 * @brief PROVISIONAL task configuration and telemetry contracts for the 5-owner split.
 *
 * STATUS: PROVISIONAL until Trialdy's updated upstream source is reconciled.
 *
 * Note: This header defines configuration/stats structures only (no unimplemented
 * task function prototypes) so existing builds and links remain unbroken during
 * phased migration. Runtime configuration is passed from `main/main.c`; components
 * must never `#include "board_config.h"`.
 */
#ifndef BLACKBOX_TASK_CONTRACTS_H
#define BLACKBOX_TASK_CONTRACTS_H

#include <stdbool.h>
#include <stdint.h>

#ifndef BLACKBOX_CONTRACTS_H
#include "blackbox_contracts.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Common scheduling epoch captured once in `app_main()` before spawning
 *        periodic sensor acquisition tasks so nominal phase offsets share one origin.
 *
 * Note: FreeRTOS tick resolution is 1 ms (`CONFIG_FREERTOS_HZ = 1000`); this
 * coordinates nominal phase offsets (e.g. +0 ms vs +5 ms) without claiming exact
 * hardware-synchronized phase alignment across independently scheduled tasks.
 */
typedef struct {
    uint32_t epoch_ticks; /**< Baseline FreeRTOS TickType_t captured in app_main() */
    uint64_t epoch_us;    /**< Baseline esp_timer_get_time() in microseconds */
    uint8_t valid;        /**< 1 when initialized by app_main() */
} bb_sched_epoch_t;

/** Configuration passed from main to `mpu_acq_task` or `bmi_acq_task`. */
typedef struct {
    bb_queue_handle_t sample_queue;     /**< Target q_samples handle */
    bb_core_sensor_id_t core_sensor;    /**< BB_SENSOR_0 or BB_SENSOR_1 */
    uint8_t storage_sensor_id;          /**< Canonical storage sensor ID */
    int32_t core_id;                    /**< FreeRTOS core affinity (1) */
    uint32_t priority;                  /**< Task priority (8 for MPU, 9 for BMI) */
    uint32_t stack_bytes;               /**< Task stack size in bytes (3072) */
    uint32_t period_ms;                 /**< Sampling period in ms (10 for 100 Hz) */
    uint32_t phase_offset_ms;           /**< Nominal startup phase offset (0 or 5 ms) */
    uint32_t io_timeout_ms;             /**< Bounded peripheral transaction timeout */
    bb_sched_epoch_t epoch;             /**< Common scheduling epoch from app_main() */
} bb_imu_acq_task_config_t;

/** Telemetry counters maintained by an IMU acquisition task. */
typedef struct {
    uint64_t samples_sent;              /**< Samples successfully pushed to q_samples */
    uint32_t queue_drops;               /**< Non-blocking q_samples full drops */
    uint32_t read_errors;               /**< Bounded peripheral read failures */
    uint32_t max_read_us;               /**< Observed max peripheral read duration (us) */
    uint32_t stack_hwm_bytes;           /**< Minimum free stack high-water mark (bytes) */
} bb_imu_acq_stats_t;

/** Configuration passed from main to `storage_writer_task`. */
typedef struct {
    bb_queue_handle_t req_queue;        /**< Input q_write_req handle */
    bb_queue_handle_t done_queue;       /**< Output q_write_done handle */
    int32_t core_id;                    /**< FreeRTOS core affinity (0) */
    uint32_t priority;                  /**< Task priority (6) */
    uint32_t stack_bytes;               /**< Task stack size in bytes (8192) */
    uint32_t max_samples_per_event;     /**< Bounded event capacity (e.g. 801 <= 2048) */
} bb_storage_writer_config_t;

/** Telemetry counters maintained by `storage_writer_task`. */
typedef struct {
    uint32_t requests_processed;        /**< Total write requests dequeued */
    uint32_t writes_ok;                 /**< Completed BB_COMPLETE_OK writes */
    uint32_t writes_failed;             /**< Completed BB_COMPLETE_FAIL writes */
    uint32_t last_write_duration_ms;    /**< Most recent event write duration (ms) */
    uint32_t max_write_duration_ms;     /**< Observed max event write duration (ms) */
    uint32_t stack_hwm_bytes;           /**< Minimum free stack high-water mark (bytes) */
} bb_storage_writer_stats_t;

/** Configuration passed from main to `ui_oled_task`. */
typedef struct {
    int32_t core_id;                    /**< FreeRTOS core affinity (0) */
    uint32_t priority;                  /**< Task priority (2) */
    uint32_t stack_bytes;               /**< Task stack size in bytes (4096) */
    uint32_t period_ms;                 /**< Refresh period in ms (500 for 2 Hz) */
    uint32_t i2c_timeout_ms;            /**< Bounded I2C transaction timeout (ms) */
    bool enabled;                       /**< true when OLED hardware is enabled */
} bb_ui_oled_task_config_t;

/** Telemetry counters maintained by `ui_oled_task`. */
typedef struct {
    uint32_t frames_rendered;           /**< Total OLED status frames flushed */
    uint32_t i2c_errors;                /**< OLED I2C transaction errors */
    uint32_t max_flush_us;              /**< Observed max OLED flush duration (us) */
    uint32_t stack_hwm_bytes;           /**< Minimum free stack high-water mark (bytes) */
} bb_ui_oled_stats_t;

/** Configuration passed from main to `core_fsm_task`. */
typedef struct {
    bb_queue_handle_t sample_queue;     /**< Input q_samples handle */
    bb_queue_handle_t write_req_queue;  /**< Output q_write_req handle */
    bb_queue_handle_t write_done_queue; /**< Input q_write_done handle */
    int32_t core_id;                    /**< FreeRTOS core affinity (1) */
    uint32_t priority;                  /**< Task priority (10) */
    uint32_t stack_bytes;               /**< Task stack size in bytes (4096) */
    uint32_t tick_wait_ms;              /**< Max q_samples wait before bb_tick() (10) */
    uint32_t status_push_period_ms;     /**< Snapshot push interval (500 ms / 2 Hz) */
    uint16_t sample_rate_hz;            /**< Nominal capture rate in Hz (100) */
    uint8_t sensor0_storage_id;         /**< Storage ID for BB_SENSOR_0 */
    uint8_t sensor1_storage_id;         /**< Storage ID for BB_SENSOR_1 */
    bool allow_trigger_fallback;        /**< Fallback BB_SENSOR_0 -> BB_SENSOR_1 */
} bb_core_fsm_task_config_t;

/** Telemetry counters maintained by `core_fsm_task`. */
typedef struct {
    uint64_t samples_dequeued;          /**< Total messages dequeued from q_samples */
    uint32_t invalid_samples;           /**< Messages with valid == 0 / READ_ERR */
    uint32_t stale_rejects;             /**< bb_ingest() BB_ERR_STALE count */
    uint32_t write_req_drops;           /**< q_write_req full drops */
    uint32_t stack_hwm_bytes;           /**< Minimum free stack high-water mark (bytes) */
} bb_core_fsm_stats_t;

#ifdef __cplusplus
}
#endif

#endif /* BLACKBOX_TASK_CONTRACTS_H */
