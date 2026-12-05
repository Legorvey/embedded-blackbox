# Modul `blackbox_interface` — Wi-Fi SoftAP, HTTP Server & `ui_oled_task`

- **Pemilik Modul (Matriks 5-Owner):** **Fakih** (`components/blackbox_interface/`).
- **Arsitek Sistem & Integrator Hardware:** **Trialdy** (`components/blackbox_core/` + `main/`).
- **Status Kanonis (Phase 15D):** Terintegrasi pada branch `feat/monorepo` dengan native **ESP-IDF v5.4.4**, *host-tested* (`12/12` Interface + `7/7` OLED), dan *cross-compiled/linked* untuk `esp32s3`. **Belum diverifikasi di hardware fisik (`UNVERIFIED ON HARDWARE`).**

## API Publik Kanonis (`blackbox_interface.h`)

- `esp_err_t bb_interface_init_with_config(const bb_interface_config_t *cfg);`
- `esp_err_t bb_interface_init(void);`
- `void bb_interface_set_led_gpio(gpio_num_t gpio_num);`
- `esp_err_t bb_interface_start(void);`
- `esp_err_t bb_interface_stop(void);`
- `esp_err_t bb_interface_deinit(void);`
- `esp_err_t bb_interface_quiesce_storage(uint32_t timeout_ms);`
- `void bb_interface_resume_storage(void);`
- `uint32_t bb_interface_get_active_download_count(void);`
- `void bb_interface_update_status(const bb_interface_status_t *new_status);`
- `bb_interface_status_t bb_interface_get_status(void);`
- `esp_err_t bb_interface_validate_ui_task_config(const bb_ui_oled_task_config_t *cfg);`
- `esp_err_t bb_interface_get_ui_stats(bb_ui_oled_stats_t *out_stats);`

## Kepemilikan Task & Sinkronisasi Status

- **`ui_oled_task`:** Di-spawn oleh `bb_interface_start()` via `xTaskCreatePinnedToCore()` menggunakan konfigurasi yang disuntikkan dari `main/main.c` (`Core 0`, `Priority 2`, `Stack 4096 B`, periode `500 ms` / `2 Hz` via `xTaskDelayUntil()` dan guard overrun `bb_sched_advance_on_overrun()`). Mengukur durasi flush dan `uxTaskGetStackHighWaterMark()` ke `bb_ui_oled_stats_t`.
- **`httpd`:** Dikonfigurasi pada `Core 0`, `Priority 5`, `Stack 8192 B` (`httpd_config_t`).
- **Sinkronisasi Status:** `bb_interface_update_status()` dan `bb_interface_get_status()` menyalin `bb_interface_status_t` di dalam `portMUX_TYPE` spinlock (`s_lock`) tanpa I2C, HTTP, filesystem, atau logging di dalam critical section. Mendukung `bb_sensor_health_t` (`UNAVAILABLE`, `INIT_ONLY`, `OK`, `FAULT`) serta flag `status_valid` agar telemetri yang belum tersedia tampil jujur sebagai `UNAVAILABLE`. Status Storage (`bb_storage_get_status()`, `bb_storage_get_stats()`) dibaca melalui API publik Storage di luar spinlock Interface.

## SoftAP Lifecycle & HTTP Reader-Lease

- **SoftAP:** `wifi_cfg.nvs_enable = 0` menjaga kepemilikan NVS tetap eksplisit. Mencatat SSID, channel, `max_connection`, mode autentikasi (`OPEN`/`WPA2-PSK`), dan IP `192.168.4.1` saat startup tanpa pernah mencetak passphrase. Event `WIFI_EVENT_AP_START`, `AP_STOP`, `AP_STACONNECTED`, dan `AP_STADISCONNECTED` memperbarui `ap_active` dan `connected_clients` secara atomik di bawah `s_lock`. Kegagalan start/stop melakukan rollback deterministik tanpa handler duplikat.
- **Catatan Hardware Terbuka:** Firmware fisik sebelumnya sempat melaporkan SoftAP start namun SSID tidak terdeteksi; kompilasi kanonis tidak membuktikan masalah RF/hardware tersebut selesai.
- **HTTP Dashboard (`GET /`):** HTML/CSS lokal mandiri (tema industrial graphite/cyan/amber, refresh `15 s`, tanpa CDN/framework eksternal) menampilkan state sistem, kesehatan sensor, status SD, SoftAP, OLED, jumlah event, kapasitas SD, dan durasi tulis (`last_write_duration_ms` / `max_write_duration_ms`). Tetap aktif saat SD tidak tersedia.
- **HTTP Reader-Lease (`GET /download?file=E<7HEX>.CSV`):** Memvalidasi nama file 8.3 secara ketat (menolak traversal, percent-encoding, `.TMP`), memakai `bb_storage_open_completed_event()`, `bb_storage_read_event_chunk()` (chunk `1024 B`, tanpa alokasi heap proporsional ukuran file, tanpa memegang mutex Storage selama transfer socket), dan selalu memanggil `bb_storage_close_event_reader()` pada jalur sukses maupun error/disconnect.
