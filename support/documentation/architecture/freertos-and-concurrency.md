# Arsitektur FreeRTOS, Penjadwalan & Konkurensi

> **Status:** Desain target untuk **DC Power Glitch Blackbox** (`blackbox_core` masih `PLANNED`), dipadukan dengan mekanisme sinkronisasi aktual pada `components/blackbox_storage/`.

---

## 1. Pembagian Task & Core Pinning (Desain Target)

| Task | Core | Status | Prioritas & Periode | Tanggung Jawab & Batasan |
|---|---|---|---|---|
| `adc_sampler_task` | **Core 1** | `PLANNED` (`blackbox_core`) | Prioritas tertinggi di Core 1, **500 Hz (`2 ms`)** | Membaca MCP3008 via `SPI3_HOST` (~24 $\mu$s), mengisi *ring/snapshot buffer* RAM, mengevaluasi ambang trigger. **Dilarang** memanggil I2C, SD/VFS, atau `malloc()`. |
| `power_ctx_task` | **Core 0** | `PLANNED` (`blackbox_core`) | Prioritas menengah, **10 Hz (`100 ms`)** | Membaca INA219 (`0x40`) via `I2C_NUM_0` dengan mutex I2C (timeout $\le 20\text{ ms}$), memperbarui cache telemetri atomik/terproteksi untuk sampler & UI. |
| `storage_writer_task` | **Core 0** | `PLANNED` (`blackbox_core`) | Prioritas di bawah akuisisi, stack **$\ge 6144\text{ B}$** | Menerima snapshot beku 1500 sampel dari Queue, memanggil `bb_storage_write_event()` (`.TMP` → `fsync` → `.CSV`), melepas kepemilikan buffer setelah selesai. |
| `ui_task` | **Core 0** | `Workbench` (perlu adaptasi) | Stack `4096 B`, periode `>= 200 ms` ($\le 5\text{ Hz}$) | Memperbarui OLED SSD1306 (`0x3C`) via mutex I2C yang sama & mengendalikan LED status. |
| `wifi` / `httpd` | **Core 0** | `Workbench` (perlu adaptasi) | Stack `httpd = 6144 B` | Melayani Wi-Fi SoftAP, status JSON, listing `bb_storage_list_completed_events()`, & unduhan chunked via *reader-lease*. |

---

## 2. Catatan Audit Timing 500 Hz (`NFR-01`)

- `sdkconfig.defaults` menetapkan `CONFIG_FREERTOS_HZ = 1000` (1 tick = `1 ms`).
- **Peringatan Rekayasa:** `vTaskDelayUntil(..., pdMS_TO_TICKS(2))` memiliki resolusi kuantisasi 1 ms dan **tidak menjamin** target jitter $< \pm 200\ \mu\text{s}$. Untuk memenuhi target jitter secara realistis, disarankan pemicuan menggunakan **`GPTimer` / `esp_timer` + `xTaskNotifyFromISR()`** dan verifikasi fisik memakai *logic analyzer* + log `esp_timer_get_time()`.
- Detail analisis lengkap ada di [`requirements-and-audit.md`](./requirements-and-audit.md#31-sampling--penjadwalan-500-hz--target-jitter-200-mus).

---

## 3. Kepemilikan Buffer & Siklus Hidup Snapshot

1. **Alokasi Statis (`NFR-03`):**
   - *Active Ring Buffer:* `500 × 16 B = 8,000 B` (atau *double/ring* statis `1500 × 16 B = 24,000 B`).
   - *Frozen Snapshot Buffer:* `1500 × 16 B = 24,000 B`.
   - Total anggaran statis: **`~48,000 B` (`~46.9 KiB`)** di SRAM (nol `malloc`/`free` di loop 500 Hz).
2. **Aturan Handoff Queue:**
   - **Dilarang** mengirim pointer *active ring buffer* ke Queue sementara Core 1 masih menulis ke buffer yang sama.
   - Kepemilikan *snapshot buffer* berpindah dari Core 1 → Writer Task saat `xQueueSend()` berhasil, dan kembali ke Core 1 hanya setelah `bb_storage_write_event()` kembali.
   - Jika *glitch* kedua terjadi saat Writer masih menulis ke microSD (`50–250 ms`), sistem wajib menerapkan kebijakan eksplisit (rekomendasi: *drop* + catat counter `dropped_events`, serta *cooldown* / histeresis *re-arm*).

---

## 4. Mekanisme Sinkronisasi Terimplementasi di `blackbox_storage`

1. **Mutex Statis FreeRTOS (`xSemaphoreCreateMutexStatic`):** Melindungi `init`, `deinit`, `write_event`, `verify_event_file`, `list_completed_events`, `self_test`, dan `get_stats`.
2. **Status *Lock-Free* (`__atomic_load_n`):** `bb_storage_get_status()` aman dipanggil kapan saja dari `ui_task` atau HTTP handler tanpa menunggu operasi tulis SD selesai.
3. **Pola *Reader Lease* (Phase 11):**
   - `bb_storage_open_completed_event()` memesan slot reader (`active_readers < max_open_files - 1`, maks 15) di bawah mutex, lalu membuka `FILE *` **di luar mutex**.
   - `bb_storage_read_event_chunk()` membaca via `fread()` **tanpa memegang mutex**.
   - `bb_storage_close_event_reader()` menutup file dan melepas slot.
   - `bb_storage_deinit()` menolak unmount (`ESP_ERR_INVALID_STATE`) selama `active_readers > 0`.
