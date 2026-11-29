# Embedded Event Black Box

> **Proyek Kelompok Mata Kuliah Sistem Tertanam (UNPAD)**  
> **Baseline Arsitektur Aktif:** Motion Event Black Box (`ESP32-S3` + `ESP-IDF v5.4.4` + `FreeRTOS`)  
> **Status Hardware Fisik:** `UNVERIFIED ON HARDWARE` (seluruh verifikasi saat ini berupa *host test*, *mocked test*, *cross-compile*, dan ELF build).

Repositori ini adalah **pusat proyek dan basis pengetahuan rekayasa (*project-centric repository*)** untuk seluruh tim **Embedded Event Black Box** (5 modul, 5 anggota tim). Komponen `blackbox_storage` (`components/blackbox_storage/`) adalah salah satu komponen di dalam proyek ini bersama modul IMU, Interface, dan Core.

---

## Peta Struktur Proyek & Kepemilikan Tim

| Komponen / Direktori | Pemilik & Peran | Status Kode & Verifikasi | Lokasi / Catatan |
|---|---|---|---|
| `blackbox_core` *(belum ada direktori)* | **Trialdy** — FreeRTOS task 100 Hz, *rolling buffer*, deteksi event, writer queue, `app_main()` gabungan | `PLANNED` (kode belum tersedia) | Kontrak di [`docs/modules/core/README.md`](./docs/modules/core/README.md) |
| `blackbox_imu_spi` (ADXL345 SPI) | **Abraham** (pembagian dg **Dzikra** *pending*) — sampling akselerometer SPI | `HARDENED` di workbench lokal (`9/9` *mocked* host test, ELF link `v5.4.4`) | Kiriman asli & workbench berstatus **local-only, git-ignored** (menunggu izin publikasi) |
| `blackbox_imu_i2c` (MPU6050 I2C) | **Abraham** (pembagian dg **Dzikra** *pending*) — sampling giroskop/akselerometer I2C | `HARDENED` di workbench lokal (`9/9` *mocked* host test, ELF link `v5.4.4`) | Kiriman asli & workbench berstatus **local-only, git-ignored** (menunggu izin publikasi) |
| `blackbox_interface` & `bb_oled_ssd1306` | **Fakih** — Wi-Fi SoftAP, HTTP server unduhan CSV, LED status, OLED opsional | `HARDENED` di workbench lokal (`16/16` *mocked* host test, build gabungan `920,076` B) | Kiriman asli & workbench berstatus **local-only, git-ignored** (menunggu izin publikasi) |
| [`components/blackbox_storage/`](./components/blackbox_storage/README.md) | **Aditya** — SDSPI, FATFS/VFS, `.TMP`→`.CSV`, CRC-32, *reader-lease* | `IMPLEMENTED` (`9/9` host test PASS, ELF build ESP-IDF `v5.4.4` PASS) | Komponen firmware kanonis + [`tests/`](./tests/run_tests.ps1) + [`evidence/`](./evidence/phase11-reader-lease-host-test-log.txt) |
| [`main/`](./main/main.c) | Starter `app_main()` (guard `GPIO_NUM_NC` aman saat pin `TBD`) | `IMPLEMENTED` (starter aman) | Menunggu integrasi `blackbox_core` |
| [`docs/`](./docs/INDEX.md) | Seluruh tim — 13 domain dokumentasi terstruktur | `ACTIVE` (publik-aman) | Panduan belajar, arsitektur, kontrak, verifikasi, & akademik |

> **Catatan Direktori Lokal (*Git-Ignored*):**  
> Direktori kiriman asli (`blackbox_imu_sensors/`, `blackbox_interface/`), *integration workbench* (`imu_integration_workbench/`, `interface_integration_workbench/`), arsip ZIP referensi, dan dokumen proposal internal dipertahankan secara lokal dan dikecualikan oleh [`.gitignore`](./.gitignore) agar tidak ter-commit tanpa izin publikasi kontributor.  
> **Catatan Keputusan Arsitektur:** Baseline aktif tetap **Motion Event Black Box**. Proposal alternatif *DC Power Glitch Blackbox* masih berstatus usulan lokal yang belum disetujui tim dan tidak diimplementasikan.

---

## Quick Start (Build & Host Test)

1. **Jalankan Host Unit Test `blackbox_storage` (9/9 kasus uji tanpa hardware):**
   ```powershell
   .\tests\run_tests.ps1
   ```
2. **Kompilasi Firmware Starter ESP-IDF v5.4.4 (`esp32s3`):**
   ```powershell
   idf.py set-target esp32s3
   idf.py build
   ```
   > **Catatan Keselamatan:** Pin SPI di [`main/main.c`](./main/main.c) masih `GPIO_NUM_NC` (`-1`), sehingga firmware starter sengaja keluar dini dan aman dikompilasi tanpa board fisik. Jangan melakukan *flash* hardware sebelum checklist [`docs/hardware/hardware-bringup.md`](./docs/hardware/hardware-bringup.md) terpenuhi.

---

## Mulai Dari Mana?

| Peran Anda | Titik Masuk Utama | Bacaan Lanjutan |
|---|---|---|
| **Mahasiswa / Pemula Embedded** | [`START_HERE.md`](./START_HERE.md) | [`docs/learning/README.md`](./docs/learning/README.md) · [`docs/project/overview.md`](./docs/project/overview.md) |
| **Anggota Tim & Integrator** | [`TEAM_MODULES.md`](./TEAM_MODULES.md) · [`TEAM_HANDOFF.md`](./TEAM_HANDOFF.md) | [`docs/team/README.md`](./docs/team/README.md) · [`docs/architecture/README.md`](./docs/architecture/README.md) |
| **Pengembang Modul Tertentu** | [`docs/modules/README.md`](./docs/modules/README.md) | [`docs/development/README.md`](./docs/development/README.md) · [`docs/verification/README.md`](./docs/verification/README.md) |
| **Persiapan Laporan & Sidang** | [`docs/academic/README.md`](./docs/academic/README.md) | [`docs/verification/verification-status.md`](./docs/verification/verification-status.md) |
| **Asisten AI (Baru Masuk)** | [`AI_CONTEXT.md`](./AI_CONTEXT.md) · [`AGENTS.md`](./AGENTS.md) | [`docs/ai-handoff/READING_ROUTER.md`](./docs/ai-handoff/READING_ROUTER.md) · [`AI_PROMPTS.md`](./AI_PROMPTS.md) |

---

## Peta Domain Dokumentasi (`docs/`)

1. **[`docs/project/`](./docs/project/README.md)** — Gambaran proyek, kebutuhan akademik, status terkini, dan roadmap.
2. **[`docs/architecture/`](./docs/architecture/README.md)** — Arsitektur sistem, kontrak data, FreeRTOS, topologi bus, anggaran memori, dan failure modes.
3. **[`docs/hardware/`](./docs/hardware/README.md)** — ESP32-S3, inventaris hardware, pemetaan GPIO (`TBD`), microSD, ADXL345, MPU6050, catatan kompatibilitas MPU9250, OLED, dan bring-up.
4. **[`docs/modules/`](./docs/modules/README.md)** — Dokumentasi mendalam `storage` (termasuk [code walkthrough](./docs/modules/storage/code-walkthrough.md)), `imu-spi`, `imu-i2c`, `interface`, `oled`, dan kontrak `core` (`PLANNED`).
5. **[`docs/learning/`](./docs/learning/README.md)** — 27 modul belajar mandiri dalam Bahasa Indonesia (dari C & pointer hingga FreeRTOS, FATFS, DMA, SoftAP, dan CRC-32).
6. **[`docs/development/`](./docs/development/README.md)** — Setup ESP-IDF v5.4.4, build, konvensi kode, alur Git, dan troubleshooting.
7. **[`docs/verification/`](./docs/verification/README.md)** — Status verifikasi jujur, strategi uji, matriks bukti, dan rencana uji hardware.
8. **[`docs/decisions/`](./docs/decisions/README.md)** — Decision log, ADR, pertanyaan terbuka, opsi arsitektur, dan risk register.
9. **[`docs/team/`](./docs/team/README.md)** — Kepemilikan 5 modul tim, papan tugas, roadmap integrasi, dan alur serah terima.
10. **[`docs/ai-handoff/`](./docs/ai-handoff/README.md)** — Sistem kolaborasi AI netral-model, *reading router*, aturan verifikasi, dan *handoff protocol*.
11. **[`docs/academic/`](./docs/academic/README.md)** — Kerangka laporan, panduan presentasi, rencana demo, dan latihan tanya-jawab dosen.
12. **[`docs/templates/`](./docs/templates/README.md)** — Template Markdown untuk keputusan, tugas, bukti uji, handoff, dan laporan bug.
13. **[`docs/references/`](./docs/references/README.md)** — Referensi datasheet resmi, dokumentasi ESP-IDF v5.4.4, dan FreeRTOS.
