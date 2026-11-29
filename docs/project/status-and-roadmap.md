# Status Proyek, Sejarah Fase & Roadmap

## 1. Riwayat Pengembangan (Phase S0â€“11F)

| Fase | Pencapaian Utama | Lokasi |
|---|---|---|
| **S0â€“S4** | Implementasi & *hardening* `blackbox_storage` (`.TMP`â†’`.CSV`, CRC-32, parser ketat, mutex statis, rollback `spi_bus_free`). | Repo Git |
| **T0â€“T10** | Suite uji host `8/8 PASS` (MinGW GCC 4.9.2 & MATLAB lcc64) + full build `embedded_blackbox.bin` (`205,056` B). | Repo Git |
| **Phase 7** | Organisasi monorepo di branch `feat/system-integration`, `.gitignore`, dan `TEAM_MODULES.md`. | Repo Git |
| **Phase 8 / 8B** | Audit & *hardening* dual-IMU (`blackbox_imu_spi`, `blackbox_imu_i2c`), `9/9` mocked host test, ELF link ESP-IDF `v5.4.4`. | `imu_integration_workbench/` |
| **Phase 9** | Migrasi `blackbox_interface` dari PlatformIO (`IDF 6.1.0`) ke native ESP-IDF `v5.4.4`, `10/10` mocked host test. | `interface_integration_workbench/` |
| **Phase 10** | Integrasi Storageâ€“Interface (unduhan CSV ber-chunk 1024 B, `quiesce_storage`), kandidat OLED `bb_oled_ssd1306`, `16/16` host test, build gabungan `920,076` B. | `interface_integration_workbench/` |
| **Phase 11** | Penambahan 5 API *reader lease* & runtime info di `blackbox_storage` (`f6cf432`), test ke-9 (`9/9 PASS`), analisis partisi/DIRAM. | Repo Git |
| **Phase 11B** | Evaluasi proposal pivot *DC Power Glitch Blackbox* (analisis dampak proposal internal *(local-only)*): rekomendasi bertahan di arsitektur Motion. | Workspace lokal |
| **Phase 11Dâ€“11E** | Dokumentasi edukatif repo, `AI_CONTEXT.md`, `AI_PROMPTS.md`, serta pengesahan workflow `Download ZIP` native GitHub. | Repo Git |
| **Phase 11F** | Pembangunan *Knowledge Base* workspace lengkap untuk seluruh 5 modul dan 5 anggota tim. | Workspace lokal + update aman repo |

## 2. Roadmap Menuju Sistem Lengkap & Kriteria Sukses

| Tahap Berikutnya | Pekerjaan Utama | Kriteria Sukses Terukur |
|---|---|---|
| **Keputusan Tim** | Konfirmasi arsitektur (Motion vs Glitch), pembagian Abraham vs Dzikra, dan izin publikasi/lisensi kode IMU & Interface. | Keputusan tercatat di `docs/decisions/` dan izin tertulis diperoleh. |
| **Impor Terotorisasi** | Mengimpor `blackbox_imu_spi`, `blackbox_imu_i2c`, dan `blackbox_interface` yang sudah di-hardening ke `components/`. | Build gabungan ESP-IDF `v5.4.4` sukses tanpa duplikasi `app_main()`. |
| **Implementasi Core** | Menerima & mengintegrasikan `blackbox_core` (100 Hz task, *rolling buffer*, detektor event, writer queue). | Simulasi event end-to-end menulis `E*.CSV` yang lolos `bb_storage_verify_event_file()`. |
| **Hardware Bring-Up** | Konfirmasi board ESP32-S3, pinout GPIO, partisi App >= 2 MiB, wiring `3.3V`, lalu uji fisik microSD + IMU + Wi-Fi. | Hardware test plan lulus tanpa brownout atau korupsi FATFS. |
