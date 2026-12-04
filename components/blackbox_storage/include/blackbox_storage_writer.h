#ifndef BLACKBOX_STORAGE_WRITER_H
#define BLACKBOX_STORAGE_WRITER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "blackbox_contracts.h"
#include "blackbox_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Static staging buffer capacity (in samples) owned by blackbox_storage_writer.
 *
 * Kept in static BSS outside the 8192 B writer task stack.
 * Accounting: 801 * sizeof(bb_storage_sample_t) (40 B) = 32,040 B, matching
 * BB_EVENT_CAPACITY (400 pre + 1 trigger + 400 post).
 */
#ifndef BB_STORAGE_WRITER_STATIC_CAPACITY
#define BB_STORAGE_WRITER_STATIC_CAPACITY 801U
#endif

/**
 * @brief Convert an immutable Core write request into a Storage event record.
 *
 * Preserves request metadata, trigger flags, sample rate, sensor IDs
 * (1=MPU6050, 2=ADXL345, 3=BMI160), and 6-axis gyroscope values when
 * `src->gyro_valid != 0` (zero-fills gyro when `src->gyro_valid == 0`, e.g. ADXL345).
 */
esp_err_t bb_storage_writer_convert_request(const bb_write_req_t *req,
                                            bb_storage_sample_t *scratch_buf,
                                            size_t scratch_cap,
                                            bb_event_record_t *out_record);

/**
 * @brief Convert and synchronously persist one write request, populating `out_done`.
 *
 * Uses the timed Storage engine (bb_storage_write_event_timed) so write_duration_ms
 * excludes queue waiting time and is not double-counted.
 */
esp_err_t bb_storage_writer_process_request(const bb_write_req_t *req,
                                            bb_storage_sample_t *scratch_buf,
                                            size_t scratch_cap,
                                            bb_write_done_t *out_done,
                                            char *out_final_path,
                                            size_t final_path_sz);

/**
 * @brief Start the dedicated asynchronous FreeRTOS Storage writer task.
 *
 * Rejects invalid configs (ESP_ERR_INVALID_ARG) and duplicate starts (ESP_ERR_INVALID_STATE).
 * Returns ESP_ERR_NO_MEM if FreeRTOS task creation fails.
 */
esp_err_t bb_storage_writer_start(const bb_storage_writer_config_t *cfg);

/**
 * @brief Return true if the dedicated Storage writer task is currently running.
 */
bool bb_storage_writer_is_running(void);

/**
 * @brief Retrieve a thread-safe snapshot of Storage writer task telemetry.
 */
esp_err_t bb_storage_writer_get_stats(bb_storage_writer_stats_t *out_stats);

#ifdef __cplusplus
}
#endif

#endif /* BLACKBOX_STORAGE_WRITER_H */
