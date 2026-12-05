# READING_ROUTER.md — Peta Bacaan Hemat Konteks untuk AI

> **Arsitektur Aktif:** **DC Power Glitch Blackbox** (Phase 12B.1). Arsitektur sebelumnya (*Motion Event Black Box*) telah berstatus historis (*superseded*).

Gunakan tabel ini untuk membaca **hanya berkas minimum yang diperlukan** sesuai pertanyaan pengguna.

| Topik Pertanyaan Pengguna | Baca Berkas Ini Saja | Jangan Memuat Ini |
|---|---|---|
| Gambaran umum proyek & status tim | `AI_CONTEXT.md`, `TEAM_MODULES.md`, `docs/project/overview.md` | Seluruh folder `docs/learning/` |
| Kebutuhan SRS, audit teknis, & keselamatan 12V | `docs/architecture/requirements-and-audit.md`, `docs/decisions/open-questions-and-risks.md` | Mengarang pin atau menyetujui uji 5 W |
| API & implementasi `blackbox_storage` | `components/blackbox_storage/include/blackbox_storage.h`, `docs/modules/storage/README.md` | `blackbox_imu_sensors/components/blackbox_storage/` (usang!) |
| Kontrak data Power (`CSV v2`) & Motion (`CSV v1`) | `docs/architecture/data-contracts.md`, `docs/architecture/system-architecture.md` | Mengubah `CSV v1` diam-diam |
| Driver MCP3008 (`blackbox_adc_spi`) & INA219 (`blackbox_power_i2c`) | `docs/modules/adc-spi/README.md`, `docs/modules/power-i2c/README.md` | Mengarang kepemilikan PIC atau kode driver |
| SoftAP, HTTP & OLED (`blackbox_interface`) | `interface_integration_workbench/components/blackbox_interface/include/blackbox_interface.h`, `docs/modules/interface/README.md` | File `.pio/build/` |
| Kontrak & tugas `blackbox_core` | `docs/modules/core/README.md`, `docs/architecture/freertos-and-concurrency.md` | Mengarang kode C untuk Core |
| Pinout GPIO, hardware, bring-up | `docs/hardware/gpio-and-bus-mapping.md`, `docs/hardware/hardware-bringup.md` | Mengarang pin fisik |
| Bukti uji & status verifikasi | `docs/verification/verification-status.md`, `evidence/phase11-reader-lease-host-test-log.txt` | Mengklaim `UNVERIFIED` sebagai lulus |
| Arsitektur Motion historis (ADXL345 / MPU6050) | `docs/modules/imu-spi/README.md`, `docs/modules/imu-i2c/README.md` | Menyajikannya sebagai arsitektur aktif |
| Edukasi mahasiswa topik tertentu | `docs/learning/<topik>.md` yang spesifik diminta | Membaca semua file sekaligus |
