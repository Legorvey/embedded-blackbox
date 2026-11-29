# Modul `blackbox_core` — Orkestrator Sistem (`PLANNED`)

> **PERINGATAN JUJUR:** Modul `blackbox_core` **BELUM TERSEDIA DI WORKSPACE** (`PLANNED / NOT IMPLEMENTED`). File sumber dari **Trialdy** belum ada di repositori ini. Jangan mengarang implementasi C untuk `blackbox_core`.

## Tanggung Jawab yang Direncanakan (DC Power Glitch Blackbox)

Berdasarkan ConOps/SRS (kontribusi Trialdy) dan hasil audit [`../../architecture/requirements-and-audit.md`](../../architecture/requirements-and-audit.md):
1. **Satu-satunya `app_main()`:** Menggantikan starter `main/main.c` untuk inisialisasi terkoordinasi (`blackbox_adc_spi`, `blackbox_power_i2c`, `blackbox_storage`, `blackbox_interface`, dan OLED).
2. **Core 1 — Akuisisi Cepat 500 Hz (`2 ms`):** Membaca `rail_mv` dari MCP3008 (`SPI3_HOST`) menggunakan mekanisme penjadwalan deterministik (audit merekomendasikan `GPTimer`/`esp_timer` + `xTaskNotifyFromISR()` untuk memenuhi target jitter $< \pm 200\ \mu\text{s}$), mengisi *ring buffer* 500 sampel (*pre-event*), menyisipkan telemetri INA219 terbaru, dan mengevaluasi ambang trigger ($V_{\text{low}}=10.5\text{ V}$, $V_{\text{high}}=13.8\text{ V}$, $I_{\max}=1.5\text{ A}$).
3. **Core 0 — Konteks 10 Hz & Writer Task:** Membaca INA219 (`I2C_NUM_0` dengan mutex $\le 20\text{ ms}$) pada 10 Hz, serta menjalankan *Storage Writer Task* (`stack >= 6144 B`) yang menerima *frozen snapshot* **1500 sampel** (`500 pre + 1000 post`) dari Queue dan memanggil `blackbox_storage`.
4. **Kepemilikan Buffer & `event_id`:** Mengelola *state machine* kepemilikan *ring/snapshot buffer* (~48 KB SRAM statis), kebijakan event kedua saat Writer sibuk, cooldown/histeresis, persistensi `event_id` antar-reboot, dan pembaruan status ke `blackbox_interface`.
