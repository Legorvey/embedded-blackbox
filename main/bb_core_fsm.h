#ifndef BB_CORE_FSM_H
#define BB_CORE_FSM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "blackbox_contracts.h"
#include "blackbox_core.h"
#include "blackbox_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Maximum q_samples messages drained per FSM iteration (bounded fairness). */
#define BB_CORE_FSM_MAX_DRAIN_PER_ITER  16U

/** Maximum completion replies drained per FSM iteration. */
#define BB_CORE_FSM_MAX_DONE_PER_ITER   4U

/** Elapsed time without a valid sample before an initialized sensor is marked FAULT (500 ms). */
#define BB_CORE_FSM_STALE_TIMEOUT_US    500000ULL

/** Health state mirroring bb_sensor_health_t without depending on interface headers. */
typedef enum {
    BB_FSM_HEALTH_UNAVAILABLE = 0,
    BB_FSM_HEALTH_INIT_ONLY   = 1,
    BB_FSM_HEALTH_OK          = 2,
    BB_FSM_HEALTH_FAULT       = 3
} bb_core_fsm_health_t;

/** Per-sensor runtime health & sample counters tracked by Core FSM. */
typedef struct {
    bool initialized;
    bool has_valid_sample;
    bool last_read_err;
    uint64_t last_valid_us;
    uint64_t valid_samples;
    uint64_t invalid_samples;
} bb_core_fsm_sensor_state_t;

/** Seam callbacks for FreeRTOS queues, monotonic clock, and Storage readiness. */
typedef struct {
    bool (*recv_sample)(void *ctx, bb_sample_msg_t *out_msg, uint32_t wait_ms);
    bool (*recv_write_done)(void *ctx, bb_write_done_t *out_done);
    bool (*send_write_req)(void *ctx, const bb_write_req_t *req);
    int64_t (*now_us)(void *ctx);
    bool (*storage_is_ready)(void *ctx);
    void *ctx;
} bb_core_fsm_io_t;

/** Single-owner Core FSM state (owned exclusively by core_fsm_task on Core 1). */
typedef struct {
    bb_core_t *core;
    bb_core_fsm_task_config_t cfg;
    bb_core_sensor_id_t active_trigger_sensor;
    uint32_t active_trigger_flag;
    bool trigger_fallback_active;
    bool writer_ready;
    uint32_t next_event_id;
    bb_core_fsm_sensor_state_t sensors[BB_SENSOR_COUNT];
    bb_core_fsm_stats_t stats;
    uint32_t token_mismatches;
    uint32_t events_dispatched;
    uint32_t completions_ok;
    uint32_t completions_fail;
    int32_t last_storage_err;
} bb_core_fsm_t;

/**
 * @brief Select boot-time trigger sensor and corresponding BB_EVENT_FLAG_TRIG_* bit.
 *
 * Preferred trigger is BB_SENSOR_0 (MPU6050 I2C -> BB_EVENT_FLAG_TRIG_I2C).
 * When MPU6050 is unavailable, SPI IMU is healthy, and allow_fallback is true,
 * selects BB_SENSOR_1 (BB_EVENT_FLAG_TRIG_SPI).
 * Runtime trigger failover is deferred so trigger ownership never switches mid-event.
 */
void bb_core_fsm_select_trigger(bool mpu_ok,
                                bool spi_ok,
                                bool allow_fallback,
                                bb_core_sensor_id_t *out_sensor,
                                uint32_t *out_flag,
                                bool *out_fallback_used);

/**
 * @brief Initialize Core FSM state around an already-initialized bb_core_t.
 */
int bb_core_fsm_init(bb_core_fsm_t *fsm,
                     bb_core_t *core,
                     const bb_core_fsm_task_config_t *cfg,
                     bool mpu_ok,
                     bool spi_ok,
                     bool writer_ready,
                     uint32_t initial_next_event_id);

/**
 * @brief Update sensor initialization flag (e.g., if a producer task failed to start).
 */
void bb_core_fsm_set_sensor_initialized(bb_core_fsm_t *fsm,
                                        bb_core_sensor_id_t sensor,
                                        bool initialized);

/**
 * @brief Validate and ingest one producer sample message at monotonic `now_us`.
 *
 * `msg->acq_timestamp_us` has queue-only lifetime and is not stored in `bb_sample_t`.
 * Invalid messages never enter LwRB as valid data and break any active trigger streak.
 */
int bb_core_fsm_handle_sample_msg(bb_core_fsm_t *fsm,
                                  const bb_sample_msg_t *msg,
                                  uint64_t now_us);

/**
 * @brief Execute one bounded Core FSM iteration:
 *        1. Drain writer completions (`q_write_done`).
 *        2. Wait/drain up to `BB_CORE_FSM_MAX_DRAIN_PER_ITER` samples (`q_samples`).
 *        3. Advance `bb_tick()` monotonic clock (even with missing sensors).
 *        4. Dispatch ready event to `q_write_req` or release lease in degraded mode.
 */
void bb_core_fsm_step(bb_core_fsm_t *fsm, const bb_core_fsm_io_t *io);

/**
 * @brief Compute explicit per-sensor health distinguishing unavailable, init-only,
 *        healthy acquisition, runtime read errors, and stale measurement timeout.
 */
bb_core_fsm_health_t bb_core_fsm_get_sensor_health(const bb_core_fsm_t *fsm,
                                                   bb_core_sensor_id_t sensor,
                                                   uint64_t now_us);

#ifdef __cplusplus
}
#endif

#endif /* BB_CORE_FSM_H */
