# START_HERE.md — Panduan Memulai Cepat

Selamat datang di repositori **Embedded Event Black Box**. Dokumen ini membantu Anda—baik mahasiswa yang baru belajar sistem tertanam, anggota tim yang akan mengintegrasikan modul, maupun asisten AI—memilih jalur baca yang paling efisien tanpa tersesat.

---

## 1. Sebelum Membaca Lebih Jauh: 4 Fakta Kunci Proyek

1. **Satu Proyek, Lima Modul:**
   - **Storage (`blackbox_storage`)**: Lengkap & terverifikasi host di [`components/blackbox_storage/`](./components/blackbox_storage/README.md) (beserta [`tests/`](./tests/run_tests.ps1) dan [`evidence/`](./evidence/phase11-reader-lease-host-test-log.txt)).
   - **IMU (`blackbox_imu_spi`, `blackbox_imu_i2c`)**: Kiriman asli (`blackbox_imu_sensors/`) dan versi *hardened* (`imu_integration_workbench/`) tersimpan sebagai direktori lokal (*git-ignored*) sambil menunggu izin publikasi kontributor. Kontrak publiknya ada di [`docs/modules/imu-spi/README.md`](./docs/modules/imu-spi/README.md) dan [`docs/modules/imu-i2c/README.md`](./docs/modules/imu-i2c/README.md).
   - **Interface & OLED (`blackbox_interface`, `bb_oled_ssd1306`)**: Kiriman asli PlatformIO (`blackbox_interface/`) dan versi *hardened* ESP-IDF v5.4.4 (`interface_integration_workbench/`) tersimpan sebagai direktori lokal (*git-ignored*). Kontrak publiknya ada di [`docs/modules/interface/README.md`](./docs/modules/interface/README.md) dan [`docs/modules/oled/README.md`](./docs/modules/oled/README.md).
   - **Core (`blackbox_core`)**: **Belum ada kode sumber** (`PLANNED`, tanggung jawab Trialdy). Kontraknya ada di [`docs/modules/core/README.md`](./docs/modules/core/README.md).
2. **Satu Repositori Git Kanonis:** Direktori akar `Black Box/` adalah satu-satunya repositori Git proyek dengan tiga branch pengembangan (`main`, `feat/blackbox-storage-hardening`, `feat/system-integration`).
3. **Status Hardware:** Seluruh sistem masih **`UNVERIFIED ON HARDWARE`**. Pin GPIO, varian board ESP32-S3, ukuran Flash/PSRAM, dan ketersediaan fisik OLED masih `TBD`.
4. **Baseline Arsitektur:** Tetap **Motion Event Black Box**. Proposal *DC Power Glitch Blackbox* masih berstatus usulan lokal yang belum disetujui tim.

---

## 2. Jalur Baca Berdasarkan Peran

### A. Mahasiswa / Pemula Sistem Tertanam
1. Baca [`docs/project/overview.md`](./docs/project/overview.md) untuk memahami masalah yang dipecahkan Black Box.
2. Buka [`docs/learning/README.md`](./docs/learning/README.md) dan ikuti urutan belajar bertahap:
   - Fondasi: [`embedded-systems.md`](./docs/learning/embedded-systems.md) → [`microcontrollers-and-esp32-s3.md`](./docs/learning/microcontrollers-and-esp32-s3.md) → [`embedded-c.md`](./docs/learning/embedded-c.md)
   - Periferal & OS: [`spi.md`](./docs/learning/spi.md) · [`i2c.md`](./docs/learning/i2c.md) · [`freertos.md`](./docs/learning/freertos.md) · [`fatfs-and-vfs.md`](./docs/learning/fatfs-and-vfs.md)
3. Gunakan [`docs/learning/glossary-and-faq.md`](./docs/learning/glossary-and-faq.md) setiap kali menemukan istilah baru.

### B. Anggota Tim & Integrator (`Core`, `IMU`, `Interface`, `Storage`)
1. Pahami batas kepemilikan di [`TEAM_MODULES.md`](./TEAM_MODULES.md), [`TEAM_HANDOFF.md`](./TEAM_HANDOFF.md), dan [`docs/team/responsibilities-and-ownership.md`](./docs/team/responsibilities-and-ownership.md).
2. Pelajari kontrak antar-modul di [`docs/architecture/data-contracts.md`](./docs/architecture/data-contracts.md) dan [`docs/architecture/bus-topology-and-resources.md`](./docs/architecture/bus-topology-and-resources.md).
3. Cek modul spesifik Anda di [`docs/modules/README.md`](./docs/modules/README.md).
4. Sebelum menyentuh hardware fisik, ikuti [`docs/hardware/hardware-bringup.md`](./docs/hardware/hardware-bringup.md).

### C. Dosen / Penilai / Reviewer Teknis
1. Lihat pemetaan kebutuhan akademik di [`docs/project/academic-requirements.md`](./docs/project/academic-requirements.md).
2. Periksa matriks bukti jujur (host test vs cross-compile vs ELF link vs hardware fisik) di [`docs/verification/verification-status.md`](./docs/verification/verification-status.md).
3. Tinjau arsitektur dan *trade-off* di [`docs/architecture/system-architecture.md`](./docs/architecture/system-architecture.md) dan [`docs/decisions/decision-log.md`](./docs/decisions/decision-log.md).

### D. Asisten AI (Session Baru Tanpa Riwayat)
1. Baca [`AGENTS.md`](./AGENTS.md) dan [`AI_CONTEXT.md`](./AI_CONTEXT.md).
2. Gunakan [`docs/ai-handoff/READING_ROUTER.md`](./docs/ai-handoff/READING_ROUTER.md) agar hanya membuka berkas yang relevan dengan pertanyaan pengguna.
3. Patuhi [`docs/ai-handoff/VERIFICATION_RULES.md`](./docs/ai-handoff/VERIFICATION_RULES.md) saat membedakan kode aktual, workbench lokal, rencana, dan hasil uji.
