# Traceability Kebutuhan ke Bukti Terukur (`FR-01`..`FR-08`, `NFR-01`..`NFR-07`)

> Tabel ringkas ini memetakan kebutuhan SRS **DC Power Glitch Blackbox** ke bukti aktual saat ini. Matriks audit lengkap tersedia di [`../architecture/requirements-and-audit.md`](../architecture/requirements-and-audit.md).

| ID | Kebutuhan Ringkas | Status Implementasi | Bukti Terukur Saat Ini |
|---|---|---|---|
| **FR-01** | Akuisisi cepat 12V via MCP3008 (`SPI3_HOST`, 500 Hz) | `PLANNED` | **Belum ada bukti** (driver belum dibuat) |
| **FR-02** | Konteks daya INA219 (`I2C_NUM_0`, 10 Hz, integer-only) | `PLANNED` | **Belum ada bukti** (driver belum dibuat) |
| **FR-03** | Capture 500 pre + 1000 post = 1500 sampel/event | `PLANNED` | **Belum ada bukti** (`blackbox_core` belum tersedia) |
| **FR-04** | Persistensi microSD (`.TMP`→`fsync`→`.CSV`, CRC-32) | `IMPLEMENTED (v1)` / `REQUIRES_ADAPTATION (v2)` | **Baseline `v1`:** `9/9` host test PASS + build `205,056` B (`2026-11-29`). **Skema `v2`:** belum diimplementasikan. |
| **FR-05** | Tampilan status lokal OLED SSD1306 non-blocking | `HARDENED (Workbench)` / `REQUIRES_ADAPTATION` | **Workbench Motion:** `16/16` mocked host test PASS. Belum dihubungkan ke telemetri listrik. |
| **FR-06** | Wi-Fi SoftAP + HTTP portal (JSON, list, download CSV) | `HARDENED (Workbench)` / `REQUIRES_ADAPTATION` | **Workbench + Lease:** `16/16` + `9/9` host test PASS. JSON Power belum dibuat. |
| **FR-07** | Driver C modular ramping (`adc_spi`, `power_i2c`, `display_i2c`) | `PLANNED` | Pola driver terverifikasi di workbench historis; driver baru belum dibuat. |
| **FR-08** | Penjadwalan FreeRTOS dual-core & Producer–Consumer | `PLANNED` | **Belum ada bukti** (`blackbox_core` belum tersedia) |
| **NFR-01** | Jitter sampling 500 Hz $< \pm 200\ \mu\text{s}$ | `PLANNED` *(Audit: perlu `GPTimer`)* | **Belum diukur** (wajib uji logic analyzer di hardware) |
| **NFR-02** | Isolasi `SPI2` vs `SPI3` & Mutex I2C ($\le 20\text{ ms}$) | `DESIGNED` / `PLANNED` | **Belum ada bukti fisik** |
| **NFR-03** | Nol `malloc` di loop, ~48 KB SRAM statis, stack Writer $\ge 6144$ B | `PLANNED` | `sdkconfig.defaults` sudah menetapkan `MAIN_TASK_STACK_SIZE=6144` |
| **NFR-04** | Domain 3.3V ketat, clamp AFE, arus $< 3.0\text{ A}$ | `DESIGN AUDIT BLOCKED` | **Temuan Kritis:** resistor `5 W` tidak aman pada $3.0\text{ A}$ ($19.8\text{ W}$) |
| **NFR-05** | Keamanan VFS HTTP & batas $\le 3$ stream | `IMPLEMENTED` (Storage Lease) | **Baseline Storage:** Test #9 (`phase11-reader-lease-host-test-log.txt`) PASS |
| **NFR-06** | ESP-IDF `v5.4.4`, 0 warning, partisi app $\ge 1.5\text{ MB}$ | `PARTIAL` | Build starter `0 warnings` PASS; `partitions.csv` final belum dibuat |
| **NFR-07** | Dokumentasi reduksi footprint Flash/RAM driver kustom | `PLANNED` | Menunggu implementasi driver Phase 12B |
