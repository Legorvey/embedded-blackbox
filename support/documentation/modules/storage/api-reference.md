# Referensi API `blackbox_storage`

Sumber kebenaran: [`components/blackbox_storage/include/blackbox_storage.h`](../../../components/blackbox_storage/include/blackbox_storage.h).

## 1. Konstanta & Enum Utama

- `BB_STORAGE_FORMAT_VERSION = 1U`, `BB_STORAGE_DEFAULT_MOUNT_POINT = "/sdcard"`, `BB_STORAGE_MAX_SAMPLES = 2048U`, `BB_STORAGE_MAX_EVENT_ID = 0x0FFFFFFFUL`.
- `bb_storage_status_t`: status kesehatan Storage (dibaca *lock-free* via `bb_storage_get_status()`).
- `bb_sensor_id_t`: `BB_SENSOR_MPU6050_I2C`, `BB_SENSOR_ADXL345_SPI`.
- `bb_event_flags_t`: bitmask penanda event.

## 2. Daftar Fungsi di `blackbox_storage.h`

### Siklus Hidup & Diagnostik
- `esp_err_t bb_storage_init(const bb_storage_config_t *cfg)` â€” Validasi pin/host/mount_point, tolak `format_if_mount_failed == true`, mount FATFS via SDSPI (rollback `spi_bus_free` jika gagal).
- `esp_err_t bb_storage_deinit(void)` â€” Menolak jika `active_readers > 0` (`ESP_ERR_INVALID_STATE`), set `unmounting = true`, unmount VFS, reset state & free SPI bus bila milik Storage.
- `bb_storage_status_t bb_storage_get_status(void)` â€” Pembacaan atomik *lock-free* (`__atomic_load_n`).
- `esp_err_t bb_storage_get_stats(bb_storage_stats_t *out_stats)` â€” Statistik penulisan, error terakhir, serta `total_bytes` / `free_bytes` partisi FAT.
- `esp_err_t bb_storage_self_test(void)` â€” Uji tulis-baca-hapus non-destruktif (`BBTEST00`).

### Validasi, Format, Persistensi & Verifikasi Event
- `esp_err_t bb_storage_validate_event(const bb_event_record_t *event)`
- `uint32_t bb_storage_compute_samples_crc32(const bb_storage_sample_t *samples, size_t count)`
- `esp_err_t bb_storage_build_event_paths(const char *mount_point, uint32_t event_id, char *out_tmp_path, size_t tmp_size, char *out_final_path, size_t final_size)`
- `bool bb_storage_is_completed_event_filename(const char *filename)`
- `esp_err_t bb_storage_format_event_csv(const bb_event_record_t *event, char *out_buf, size_t buf_size, size_t *out_len)`
- `esp_err_t bb_storage_write_event(const bb_event_record_t *event, char *out_final_path, size_t final_path_size)`
- `esp_err_t bb_storage_verify_event_file(const char *file_path, uint32_t expected_event_id, size_t expected_sample_count)`
- `esp_err_t bb_storage_list_completed_events(char out_filenames[][BB_STORAGE_MAX_FILENAME_LEN], size_t max_files, size_t *out_count)`

### Runtime Info & *Reader Lease* (Phase 11)
- `esp_err_t bb_storage_get_runtime_info(char *out_mount_point, size_t mount_point_size, int *out_max_open_files)`
- `esp_err_t bb_storage_open_completed_event(const char *filename, bb_storage_event_reader_t **out_reader, uint64_t *out_file_size)`
- `esp_err_t bb_storage_read_event_chunk(bb_storage_event_reader_t *reader, void *out_buf, size_t buf_size, size_t *out_bytes_read)`
- `esp_err_t bb_storage_close_event_reader(bb_storage_event_reader_t *reader)`
- `uint32_t bb_storage_get_active_reader_count(void)`

### Test Hooks (Khusus Build `BB_STORAGE_HOST_TEST`)
- `bb_storage_test_set_faults(...)`, `bb_storage_test_reset_faults(void)`, `bb_storage_test_get_counters(...)`.
