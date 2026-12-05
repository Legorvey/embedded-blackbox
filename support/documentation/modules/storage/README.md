# Modul `blackbox_storage` â€” Penyimpanan Event microSD

- **Pemilik:** Aditya (Terkonfirmasi)
- **Lokasi Kanonis:** [`components/blackbox_storage/`](../../../components/blackbox_storage/README.md)
- **Peringatan Provenance:** Jangan gunakan salinan lama di `blackbox_imu_sensors/components/blackbox_storage/`.
- **Status Verifikasi:** `12/12 PASS` host tests (MinGW GCC 4.9.2 `-Wall -Wextra -Werror`), ESP-IDF v5.4.4 `esp32s3` build (`BB_PROFILE_TRIALDY_PROPOSED=1`) `924,872` B (`0` project warnings, compile/link only), **`UNVERIFIED ON HARDWARE`**.

## Phase 15B — Dedicated Storage Writer & Timing Instrumentation

- **Writer API (`blackbox_storage_writer.h`):**
  - `bb_storage_writer_start(const bb_storage_writer_config_t *cfg)`: injects `req_queue`, `done_queue`, `core_id` (`0`), `priority` (`6`), `stack_bytes` (`8192`), and `max_samples_per_event` from `main/main.c`. Rejects invalid configs (`ESP_ERR_INVALID_ARG`), duplicate starts (`ESP_ERR_INVALID_STATE`), and task creation failures (`ESP_ERR_NO_MEM`).
  - `bb_storage_writer_is_running()` and `bb_storage_writer_get_stats(bb_storage_writer_stats_t *out_stats)`: thread-safe (`portMUX_TYPE`) task state & telemetry snapshot.
  - `bb_storage_writer_convert_request()` & `bb_storage_writer_process_request()`: portable request-to-`bb_event_record_t` conversion and synchronous timed persistence.
- **Request/Completion & Buffer Lifetime:**
  - `storage_writer_task` blocks on `q_write_req` (`portMAX_DELAY`), reads immutable `req.job.samples` (`event_buf` leased by `blackbox_core`), never mutates Core FSM or calls `bb_complete()`, and delivers `bb_write_done_t` (`token`, `result`, `storage_err`, `write_duration_ms`) via `xQueueSend(..., portMAX_DELAY)` without discarding completions.
  - Static conversion staging buffer `s_writer_samples[BB_STORAGE_WRITER_STATIC_CAPACITY]` (`1024 × 40 B = 40,960 B`) resides in static BSS outside the `8192 B` writer stack.
- **Timing Semantics (`last_write_duration_ms`, `max_write_duration_ms`):**
  - Measured via `esp_timer_get_time()` inside `bb_storage_write_event_timed()` (with deterministic host clock seam `bb_storage_test_set_time_source()`).
  - Covers validation, mutex wait/acquisition, file open, CSV serialization + CRC32, `fflush`, `fsync`, `fclose`, `rename`, and failure cleanup. Excludes `q_write_req` queue wait time and `bb_storage_self_test()`. Failed persistence attempts update both `last_write_duration_ms` and `max_write_duration_ms`.
- **Fault-Injection Coverage & Remaining Verification:**
  - `tests/test_blackbox_storage_host.c` (`12/12 PASS`): includes writer failure/recovery (`fail_write_io`, `fail_fflush`, `fail_fsync`, `fail_fclose`, `fail_rename`, `fail_rename_enospc`), reader-lease held during write failure, and deterministic timing statistics.
  - FreeRTOS runtime WCET (`<= 300 ms` target), stack HWM, and physical SD card endurance remain **`UNVERIFIED ON HARDWARE`**.
  - Provisional contract note: `bb_storage_writer_convert_request()` preserves `MPU6050 = 1`, `ADXL345 = 2`, `BMI160 = 3` and zero-fills `gyro_*_mdps` until `bb_sample_t` in `blackbox_core` retains gyro data (Phase 15E / upstream reconciliation).

## Peta Dokumen Storage

1. [`api-reference.md`](./api-reference.md) â€” Daftar lengkap seluruh fungsi publik, struct konfigurasi, struct event/sampel, dan *test hooks*.
2. [`implementation-and-csv-crc32.md`](./implementation-and-csv-crc32.md) â€” Mekanisme mount SDSPI/FATFS, penulisan atomik `.TMP`â†’`.CSV`, skema CSV `v1`, dan kalkulasi IEEE 802.3 CRC-32.
3. [`concurrency-and-reader-leases.md`](./concurrency-and-reader-leases.md) â€” Mutex statis FreeRTOS, status atomik *lock-free*, dan pola *reader lease* Phase 11 untuk HTTP download aman.
4. [`integration-and-troubleshooting.md`](./integration-and-troubleshooting.md) â€” Contoh pemanggilan untuk `blackbox_core` & `blackbox_interface`, error codes, dan solusi masalah umum.

## Urutan Belajar yang Disarankan

1. Baca [`api-reference.md`](./api-reference.md) untuk mengenal batas kontrak publik.
2. Pelajari [`implementation-and-csv-crc32.md`](./implementation-and-csv-crc32.md) sambil membaca [`docs/CODE_WALKTHROUGH.md`](./code-walkthrough.md).
3. Pahami [`concurrency-and-reader-leases.md`](./concurrency-and-reader-leases.md) sebelum menghubungkan `blackbox_interface` atau `blackbox_core`.
