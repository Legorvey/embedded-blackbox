# Traceability Kebutuhan ke Bukti Terukur

| Kebutuhan Teknis | Implementasi | Bukti Terukur Saat Ini |
|---|---|---|
| Tidak boleh auto-format microSD | `bb_storage_init()` menolak `format_if_mount_failed=true` | Suite uji Storage #1 (`9/9 PASS`) |
| Tidak ada file CSV setengah jadi terbaca HTTP | `.TMP` → `fsync` → `rename` + `is_completed_event_filename()` | Suite uji Storage #4, #5, #7 (`9/9 PASS`) + `example-event-simulated.csv` |
| Deteksi korupsi bit pada rekaman | IEEE 802.3 CRC-32 di footer + parser ketat | Suite uji Storage #3, #4 (`9/9 PASS`) |
| Unduhan HTTP tidak memblokir penulisan SD | *Reader lease* di luar mutex + `deinit()` cek `active_readers` | Suite uji Storage #9 (`phase11-reader-lease-host-test-log.txt`) |
| Sensor ADXL345 & MPU6050 menghasilkan `mg`/`mdps` | `blackbox_imu_spi` & `blackbox_imu_i2c` (workbench) | `run_imu_tests.ps1` (`9/9 PASS`) + `test_storage_compat.c` |
| Interface terhubung ke Storage & hemat RAM | Listing + chunked CSV `1024 B` di workbench | `run_interface_tests.ps1` (`16/16 PASS`) + `phase10-build-and-test-log.txt` |
| Akuisisi 100 Hz, ring buffer, dan uji fisik | `blackbox_core` (`PLANNED`) + hardware fisik | **Belum ada bukti** (`PLANNED` / `UNVERIFIED ON HARDWARE`) |
