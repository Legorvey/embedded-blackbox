# Arsitektur FreeRTOS & Konkurensi

## 1. Pembagian Task & Prioritas (Aktual vs Rencana)

| Task | Status | Pemilik | Stack & Prioritas | Tanggung Jawab |
|---|---|---|---|---|
| `sensor_task` *(Rencana)* | `PLANNED` | `blackbox_core` | Prioritas tinggi, `vTaskDelayUntil` 10 ms (`100 Hz`) | Membaca ADXL345 & MPU6050 ke *rolling buffer* RAM; deteksi trigger. **Dilarang** memanggil `bb_storage_write_event()`. |
| `storage_writer_task` *(Rencana)* | `PLANNED` | `blackbox_core` | Stack `>= 4096–6144 B`, prioritas di bawah sampling | Menerima `bb_event_record_t` dari Queue, memanggil `bb_storage_write_event()`, memberi sinyal `quiesce` bila perlu. |
| `ui_task` | `HARDENED (Workbench)` | `blackbox_interface` | Stack `4096 B` (Kconfig), prioritas `2`, periode `1000 ms` | Mengendalikan LED indikator & memperbarui OLED opsional. |
| `httpd` & Wi-Fi tasks | `HARDENED (Workbench)` | `esp_http_server` / Wi-Fi | Stack `httpd = 6144 B` (Kconfig) | Melayani SoftAP, `GET /`, `GET /download?file=...` ber-chunk `1024 B`. |

> **Syarat Kritis `sdkconfig.defaults`:** `CONFIG_FREERTOS_HZ=1000` (1 tick = 1 ms) wajib aktif agar periode 10 ms (100 Hz) pada `vTaskDelayUntil` presisi. Nilai default Interface lama (`100 Hz`) terlalu kasar (10 ms = 1 tick).

## 2. Mekanisme Sinkronisasi di `blackbox_storage`

1. **Mutex Statis FreeRTOS (`xSemaphoreCreateMutexStatic`):** Melindungi `init`, `deinit`, `write_event`, `verify_event_file`, `list_completed_events`, `self_test`, dan `get_stats`. Menggunakan alokasi statis agar tidak gagal karena fragmentasi heap.
2. **Status *Lock-Free* (`__atomic_load_n`):** `bb_storage_get_status()` aman dipanggil dari UI task tanpa pernah terblokir oleh penulisan SD card.
3. **Pola *Reader Lease* (Phase 11):**
   - `bb_storage_open_completed_event()` memesan slot reader (`active_readers < max_open_files - 1`, maks 15) di bawah mutex, lalu membuka `FILE *` **di luar mutex**.
   - `bb_storage_read_event_chunk()` membaca via `fread()` **tanpa mutex**, sehingga klien Wi-Fi lambat tidak menghentikan penulisan event baru.
   - `bb_storage_close_event_reader()` menutup file dan mengurangi `active_readers`.
   - `bb_storage_deinit()` menolak unmount (`ESP_ERR_INVALID_STATE`) selama `active_readers > 0`.
