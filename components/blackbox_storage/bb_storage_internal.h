#ifndef BB_STORAGE_INTERNAL_H
#define BB_STORAGE_INTERNAL_H

#include "blackbox_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Internal timed event persistence entry point.
 *
 * Measures complete persistence duration (validation, mutex acquisition, open,
 * CSV serialization + CRC32, fflush, fsync, fclose, rename, and failure cleanup)
 * while excluding request queue wait time.
 */
esp_err_t bb_storage_write_event_timed(const bb_event_record_t *event,
                                       char *out_final_path,
                                       size_t final_path_size,
                                       uint32_t *out_duration_ms);

#ifdef __cplusplus
}
#endif

#endif /* BB_STORAGE_INTERNAL_H */
