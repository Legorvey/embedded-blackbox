# Domain `architecture/` — Arsitektur Sistem & Kontrak Teknis

Domain ini mendokumentasikan desain arsitektur **DC Power Glitch Blackbox (Electrical Event Data Recorder)** sebagai baseline aktif proyek, memisahkan secara tegas antara **implementasi aktual** (`components/blackbox_storage/`), **kebutuhan & hasil audit SRS** (`requirements-and-audit.md`), **aset workbench lokal** (*git-ignored*), dan **komponen yang masih direncanakan (`PLANNED`)**.

## Daftar Dokumen

- [`requirements-and-audit.md`](./requirements-and-audit.md) — **Wajib baca pertama:** Audit rekayasa lengkap atas `FR-01`..`FR-08` & `NFR-01`..`NFR-07`, temuan keselamatan listrik (resistor 5 W), determinisme 500 Hz, dan kepemilikan buffer.
- [`system-architecture.md`](./system-architecture.md) — Diagram blok 5 tanggung jawab sistem, *state machine* (`INIT/SELF-TEST` → `ARMED` → `TRIGGERED` → `COMMIT` / `DEGRADED`), alur data, dan FMEA.
- [`data-contracts.md`](./data-contracts.md) — Usulan kontrak data Power (`bb_power_sample_t`, skema `CSV v2`) serta kompatibilitas kontrak `CSV v1` (`bb_storage_sample_t`, `bb_event_record_t`) yang saat ini ada di `blackbox_storage.h`.
- [`freertos-and-concurrency.md`](./freertos-and-concurrency.md) — Arsitektur task dual-core (Core 1 500 Hz + Core 0 10 Hz/Writer/Wi-Fi/OLED), mutex statis Storage, status *lock-free*, dan *reader-lease* APIs.
- [`bus-topology-and-resources.md`](./bus-topology-and-resources.md) — Pemisahan `SPI2_HOST` (microSD) & `SPI3_HOST` (MCP3008), berbagi `I2C_NUM_0` (INA219 + SSD1306), anggaran RAM 48 KB & partisi Flash $\ge 1.5\text{--}2.0\text{ MB}$, dan aturan `vfs_fat.c`.
- [`five-owner-migration.md`](./five-owner-migration.md) — **Phase 15A:** Catatan migrasi arsitektur 5-owner FreeRTOS (Motion Event Black Box), kontrak IPC sementara (`blackbox_contracts`), pemisahan bukti hardware kontributor vs firmware kanonis, dan diskrepansi tertunda.
