# START_HERE.md — Panduan Memulai Cepat

Selamat datang di repositori **DC Power Glitch Blackbox** (*Embedded Event Black Box*). Dokumen ini membantu Anda—baik mahasiswa yang baru belajar sistem tertanam, anggota tim yang akan mengintegrasikan modul, maupun asisten AI—memilih jalur baca yang paling efisien.

---

## 1. Sebelum Membaca Lebih Jauh: 4 Fakta Kunci Proyek

1. **Arah Arsitektur Aktif (Phase 12A): DC Power Glitch Blackbox:**
   - Memantau rel **12V DC** dengan **MCP3008** (SPI3, 500 Hz) + **INA219** (I2C, 10 Hz) untuk menangkap *voltage sag* / *brownout* (`500` *pre-event* + `1000` *post-event* = `1500` sampel) ke microSD via **ESP32-S3** (ESP-IDF v5.4.4 + FreeRTOS).
   - Arsitektur sebelumnya (*Motion Event Black Box*: ADXL345 + MPU6050) telah berstatus historis (*superseded*), dengan kode workbench-nya tetap dilestarikan secara lokal.
2. **Status Modul Saat Ini:**
   - **Storage (`blackbox_storage`)**: Terimplementasi & terverifikasi host (`9/9 PASS`) untuk skema `CSV v1` di [`components/blackbox_storage/`](./components/blackbox_storage/README.md); perlu adaptasi `CSV v2` Power.
   - **Drivers Baru (`blackbox_adc_spi`, `blackbox_power_i2c`)**: `PLANNED` (belum ada kode, PIC `TBD`).
   - **Interface & OLED (`blackbox_interface`, `bb_oled_ssd1306`)**: Versi *hardened* ESP-IDF v5.4.4 tersimpan di workbench lokal (*git-ignored*), perlu adaptasi telemetri listrik.
   - **Core (`blackbox_core`)**: `PLANNED` (sumber dari Trialdy belum tersedia di workspace).
3. **Satu Repositori Git Kanonis:** Direktori akar `Black Box/` adalah satu-satunya repositori Git proyek (`main`, `feat/blackbox-storage-hardening`, `feat/system-integration`).
4. **Status Hardware & Keselamatan:** Seluruh sistem masih **`UNVERIFIED ON HARDWARE`**. Pin GPIO masih `TBD`, dan perakitan beban uji 12V wajib memenuhi gerbang keselamatan di [`docs/architecture/requirements-and-audit.md`](./docs/architecture/requirements-and-audit.md) (perbaikan resistor 5 W, *no mains voltage*).

---

## 2. Jalur Baca Berdasarkan Peran

### A. Mahasiswa / Pemula Sistem Tertanam
1. Baca [`docs/project/overview.md`](./docs/project/overview.md) untuk memahami masalah *voltage sag* & *event-based recording*.
2. Buka [`docs/learning/README.md`](./docs/learning/README.md) dan ikuti urutan belajar bertahap:
   - Kelistrikan & ADC: [`dc-power-and-glitches.md`](./docs/learning/dc-power-and-glitches.md) → [`analog-front-end-and-rc-filtering.md`](./docs/learning/analog-front-end-and-rc-filtering.md) → [`mcp3008-spi-adc.md`](./docs/learning/mcp3008-spi-adc.md) → [`ina219-and-current-shunts.md`](./docs/learning/ina219-and-current-shunts.md)
   - Periferal & OS: [`spi.md`](./docs/learning/spi.md) · [`i2c.md`](./docs/learning/i2c.md) · [`freertos.md`](./docs/learning/freertos.md) · [`fatfs-and-vfs.md`](./docs/learning/fatfs-and-vfs.md)
3. Gunakan [`docs/learning/glossary-and-faq.md`](./docs/learning/glossary-and-faq.md) setiap kali menemukan istilah baru.

### B. Anggota Tim & Integrator (`Core`, `ADC/Power`, `Interface`, `Storage`)
1. Pahami audit kebutuhan & keselamatan di [`docs/architecture/requirements-and-audit.md`](./docs/architecture/requirements-and-audit.md).
2. Cek kepemilikan & papan tugas di [`TEAM_MODULES.md`](./TEAM_MODULES.md), [`TEAM_HANDOFF.md`](./TEAM_HANDOFF.md), dan [`docs/team/task-board-and-integration-roadmap.md`](./docs/team/task-board-and-integration-roadmap.md).
3. Pelajari kontrak data & bus di [`docs/architecture/data-contracts.md`](./docs/architecture/data-contracts.md) dan [`docs/architecture/bus-topology-and-resources.md`](./docs/architecture/bus-topology-and-resources.md).
4. Sebelum menyentuh hardware fisik, ikuti [`docs/hardware/hardware-bringup.md`](./docs/hardware/hardware-bringup.md).

### C. Dosen / Penilai / Reviewer Teknis
1. Lihat pemetaan kebutuhan akademik di [`docs/project/academic-requirements.md`](./docs/project/academic-requirements.md).
2. Periksa matriks bukti jujur di [`docs/verification/verification-status.md`](./docs/verification/verification-status.md) dan [`docs/verification/requirement-traceability-and-evidence.md`](./docs/verification/requirement-traceability-and-evidence.md).
3. Tinjau arsitektur dan ADR-001..005 di [`docs/decisions/architecture-decision-records.md`](./docs/decisions/architecture-decision-records.md).

### D. Asisten AI (Session Baru Tanpa Riwayat)
1. Baca [`AGENTS.md`](./AGENTS.md) dan [`AI_CONTEXT.md`](./AI_CONTEXT.md).
2. Gunakan [`docs/ai-handoff/READING_ROUTER.md`](./docs/ai-handoff/READING_ROUTER.md) agar hanya membuka berkas yang relevan dengan pertanyaan pengguna.
3. Patuhi [`docs/ai-handoff/VERIFICATION_RULES.md`](./docs/ai-handoff/VERIFICATION_RULES.md) saat membedakan kode aktual, kontrak target, rencana, dan hasil uji.
