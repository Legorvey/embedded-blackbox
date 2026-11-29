# Modul `blackbox_interface` â€” Wi-Fi SoftAP, HTTP Server & LED

- **Pemilik:** **Fakih** (Terkonfirmasi).
- **Kiriman Asli:** `blackbox_interface/components/blackbox_interface/include/blackbox_interface.h` *(local-only, git-ignored)* (PlatformIO + `sdkconfig` ESP-IDF `6.1.0`, `/download` masih stub statis, OLED masih `ESP_LOGI`).
- **Versi Hardened (Workbench):** `interface_integration_workbench/components/blackbox_interface/include/blackbox_interface.h` *(local-only, git-ignored)* (native **ESP-IDF v5.4.4**, terintegrasi dengan `blackbox_storage`, `16/16` host test, build gabungan `920,076` B).

## API Publik (`interface_integration_workbench/.../blackbox_interface.h`)

- **Siklus Hidup:** `bb_interface_init_with_config(cfg)`, `bb_interface_init()`, `bb_interface_start()`, `bb_interface_stop()`, `bb_interface_deinit()`.
- **Koordinasi Storage:** `bb_interface_quiesce_storage(timeout_ms)`, `bb_interface_resume_storage()`, `bb_interface_get_active_download_count()`.
- **Status:** `bb_interface_update_status(const bb_interface_status_t *new_status)` (dilindungi spinlock `portMUX_TYPE`).

## Perilaku & Konfigurasi (`Kconfig`)

- **Wi-Fi SoftAP:** AP-only (`BlackBox_ESP32S3` / `blackbox123`, WPA2-PSK, `WIFI_STORAGE_RAM`, `nvs_enable = false`).
- **HTTP Server (`esp_http_server`):** `GET /` menampilkan status + daftar file dari `bb_storage_list_completed_events()`; `GET /download?file=E...CSV` melakukan *streaming* ber-chunk `1024 B` melalui `fopen`/`fread` + pembatasan `max_concurrent_downloads` (`1..3`).
- **Catatan Sinkronisasi:** `blackbox_storage` sudah menyediakan API *reader lease* Phase 11 (`bb_storage_open_completed_event`, dll.) sebagai kontrak yang lebih aman saat integrasi akhir.
