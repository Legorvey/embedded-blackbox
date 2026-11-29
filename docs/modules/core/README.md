# Modul `blackbox_core` — Orkestrator Sistem (`PLANNED`)

> **PERINGATAN JUJUR:** Modul `blackbox_core` **BELUM ADA KODE SUMBERNYA** (`PLANNED / NOT IMPLEMENTED`). Belum ada file `.c` atau `.h` yang diterima dari **Trialdy**. Jangan mengarang implementasi atau mengklaim modul ini sudah selesai.

## Tanggung Jawab yang Direncanakan (Kontrak Integrasi)

Berdasarkan `TEAM_MODULES.md` dan `docs/architecture/`:
1. **Satu-satunya `app_main()`:** Menggantikan 3 `app_main()` demo/starter yang terpisah.
2. **Inisialisasi Terkoordinasi:** Memanggil `bb_adxl345_init()`, `bb_mpu6050_init()`, `bb_storage_init()`, dan `bb_interface_init_with_config()` + `bb_interface_start()` dengan pinout board yang sudah dikonfirmasi.
3. **Task Sampling 100 Hz:** Menggunakan `vTaskDelayUntil` (tick `10 ms` pada `CONFIG_FREERTOS_HZ=1000`), membaca kedua IMU, dan mengisi *rolling ring buffer* di RAM.
4. **Detektor Event & Snapshot:** Mendeteksi pemicu guncangan, membekukan sampel *pre-event* + *post-event* (`<= 2048` sampel), dan mengonversinya menjadi `bb_event_record_t` (`mg`, `mdps`, `offset_ms`, `uint64_t timestamp_us`).
5. **Writer Task & Queue:** Mengirim `bb_event_record_t` ke *writer task* berprioritas lebih rendah (`stack >= 4096–6144 B`) yang memanggil `bb_storage_write_event()`.
6. **Manajemen `event_id` & Status:** Menjaga `event_id` unik antar-reboot agar tidak ditolak (`ESP_ERR_INVALID_STATE`) serta memanggil `bb_interface_update_status()`.
