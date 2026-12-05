# Strategi Uji & Indeks Kasus Uji

## 1. Empat Tingkat Verifikasi

1. **Tingkat 1 — Host Unit, Fault-Injection & Concurrency Tests:** Menguji logika C murni dengan mock hardware (`BB_STORAGE_HOST_TEST`, `imu_host_mocks.c`, `interface_host_mocks.c`).
2. **Tingkat 2 — Cross-Compilation (`-Wall -Wextra -Werror`):** Memverifikasi kompatibilitas header ESP-IDF v5.4.4 pada `xtensa-esp32s3-elf-gcc`.
3. **Tingkat 3 — Full Firmware Build & ELF Link:** `idf.py build` memastikan tidak ada simbol hilang atau konflik dependensi.
4. **Tingkat 4 — Eksekusi Hardware Fisik:** *Belum dijalankan* (`UNVERIFIED ON HARDWARE`).

## 2. Indeks Kasus Uji Aktual

- **Storage (`9` suite di `test_blackbox_storage_host.c`):**
  1. Validasi config & penolakan `format_if_mount_failed=true` / pin invalid.
  2. Pembentukan path 8.3 & filter `bb_storage_is_completed_event_filename()`.
  3. Format CSV v1 & determinisme IEEE 802.3 CRC-32.
  4. Penulisan atomik `.TMP -> .CSV` & verifikasi ulang file.
  5. *Fault injection* (11 titik: gagal `fopen`, `fprintf`, `fflush`, `fsync`, `rename`, `ENOSPC`).
  6. Penolakan overwrite `event_id` duplikat & `self_test` non-destruktif (`BBTEST00`).
  7. `bb_storage_list_completed_events()` mengabaikan `.TMP`.
  8. Uji konkurensi multithread (4 thread Win32).
  9. Uji *reader lease* & keamanan `bb_storage_deinit()` saat reader aktif (Phase 11).
- **IMU Workbench (`9` kasus di `test_dual_imu_host.c` & `test_storage_compat.c`):** Validasi pin/clock/range, `DEVID`/`WHO_AM_I`, jeda wake-up, rollback init, timestamp negatif, dan konversi ke `bb_storage_sample_t`.
- **Interface & OLED Workbench (`16` kasus di `test_blackbox_interface_host.c`, `test_oled_ssd1306_host.c`, `experimental_storage_lease/test_storage_lease_exp.c`):** Lifecycle SoftAP/HTTP, query validation, chunked download, `quiesce_storage`, serta render/flush SSD1306.
