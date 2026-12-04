#ifndef BB_BMI160_ACQ_H
#define BB_BMI160_ACQ_H

#include <stdbool.h>
#include <stdint.h>

#include "bb_bmi160_spi.h"
#include "blackbox_contracts.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Seam function types for deterministic host testing of BMI160 acquisition.
 */
typedef esp_err_t (*bb_bmi160_read_fn_t)(bb_bmi160_sample_t *out_sample);
typedef bool (*bb_bmi160_enqueue_fn_t)(bb_queue_handle_t queue, const bb_sample_msg_t *msg);
typedef int64_t (*bb_bmi160_time_us_fn_t)(void);

/**
 * @brief Build a 48-byte `bb_sample_msg_t` from a BMI160 sample or fault.
 *
 * Always zero-initializes `out_msg` first so stale measurements are never reused
 * as valid. Preserves signed accel_mg and gyro_mdps (including valid 0 readings).
 */
void bb_bmi160_acq_build_sample_msg(const bb_bmi160_sample_t *sample,
                                    esp_err_t read_err,
                                    uint64_t fallback_ts_us,
                                    bb_core_sensor_id_t core_sensor,
                                    uint8_t storage_sensor_id,
                                    bb_sample_msg_t *out_msg);

/**
 * @brief Execute one bounded periodic acquisition step (read, time, build, enqueue).
 */
void bb_bmi160_acq_step(const bb_imu_acq_task_config_t *cfg,
                        bb_bmi160_read_fn_t read_fn,
                        bb_bmi160_enqueue_fn_t enqueue_fn,
                        bb_bmi160_time_us_fn_t time_us_fn,
                        bb_imu_acq_stats_t *io_stats);

/**
 * @brief Validate BMI160 acquisition task configuration and tick representability.
 */
esp_err_t bb_bmi160_acq_validate_config(const bb_imu_acq_task_config_t *cfg);

/**
 * @brief Start the dedicated periodic FreeRTOS BMI160 acquisition task (`bmi_acq`).
 *
 * Lifetime & Ownership:
 * - `bb_bmi160_init()` must succeed before calling `bb_bmi160_acq_start()`.
 * - `*cfg` is copied by value; caller need not keep `cfg` alive after return.
 * - `cfg->sample_queue` (`q_samples`) must be created before start and outlive the task.
 * - Duplicate starts are rejected with `ESP_ERR_INVALID_STATE`.
 * - Once started, the task runs indefinitely until system reset.
 */
esp_err_t bb_bmi160_acq_start(const bb_imu_acq_task_config_t *cfg);

/**
 * @brief Return true if the BMI160 acquisition task is currently running.
 */
bool bb_bmi160_acq_is_running(void);

/**
 * @brief Retrieve a thread-safe snapshot of BMI160 acquisition telemetry.
 */
esp_err_t bb_bmi160_acq_get_stats(bb_imu_acq_stats_t *out_stats);

#ifdef __cplusplus
}
#endif

#endif /* BB_BMI160_ACQ_H */
