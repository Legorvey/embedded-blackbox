# Agent Instructions (`AGENTS.md`)

Panduan operasional ringkas untuk *coding assistant* yang bekerja pada repositori **Embedded Event Black Box**. Untuk konteks lengkap, riwayat fase, dan inventaris modul, baca [`AI_CONTEXT.md`](AI_CONTEXT.md) terlebih dahulu.

---

## 1. Ruang Lingkup, Status Arsitektur & Sumber Kebenaran

- **Fokus Repositori:** Mengembangkan, menguji, dan memelihara komponen kanonis **`blackbox_storage`** (`components/blackbox_storage/`), *starter* `main/main.c`, suite uji host (`tests/`), bukti (`evidence/`), dan dokumentasi (`docs/`).
- **Status Arsitektur:** Baseline resmi saat ini tetap **Motion Event Black Box** (5 modul ESP-IDF). Proposal alternatif (*DC Power Glitch Blackbox*) telah dievaluasi pada Phase 11B dengan rekomendasi mempertahankan arsitektur Motion; keputusan final tim masih **pending**. Jangan mengimplementasikan atau mengasumsikan perubahan arsitektur tanpa keputusan tim yang disahkan.
- **Hierarki Sumber Kebenaran:**
  1. Kode sumber & header aktual (`components/blackbox_storage/include/blackbox_storage.h`, `blackbox_storage.c`, `main/main.c`, `sdkconfig.defaults`).
  2. Pengujian & bukti terukur (`tests/`, `evidence/`).
  3. Kontrak & konteks repositori (`AI_CONTEXT.md`, `TEAM_MODULES.md`, `docs/02-KONTRAK-INTEGRASI.md`, `docs/12-HARDWARE-AND-CONFIGURATION.md`).
- **Bacaan Wajib Sebelum Mengubah Apa Pun:** [`AI_CONTEXT.md`](AI_CONTEXT.md), [`TEAM_MODULES.md`](TEAM_MODULES.md), [`docs/02-KONTRAK-INTEGRASI.md`](docs/02-KONTRAK-INTEGRASI.md), dan [`docs/12-HARDWARE-AND-CONFIGURATION.md`](docs/12-HARDWARE-AND-CONFIGURATION.md).

---

## 2. Tugas Penjelasan vs Tugas Pengkodean

- **Permintaan penjelasan / edukasi / review saja TIDAK memberi otorisasi untuk mengubah atau mengeksekusi kode.**
- Jika pengguna hanya bertanya tentang proyek atau meminta bantuan belajar, jawab berdasarkan berkas yang ada tanpa mengedit file, menjalankan build, atau membuat commit.

---

## 3. Batas Modul Kanonis, *Workbench* Eksternal & Izin Kontributor

- **Storage Kanonis:** `components/blackbox_storage/` di repositori ini adalah satu-satunya sumber kanonis Storage. **Jangan pernah** menimpanya dengan salinan lama yang ada di paket sensor eksternal.
- ***Workbench* Eksternal:** Driver IMU (`blackbox_imu_spi`, `blackbox_imu_i2c`) dan `blackbox_interface` berada di *workbench* lokal luar repositori (lihat [`docs/09`](docs/09-IMU-DRIVER-INTEGRATION.md)–[`docs/11`](docs/11-STORAGE-INTERFACE-INTEGRATION.md)). **Jangan** mengimpor atau menyalin kode kontributor eksternal (Abraham/Dzikra/Fakih/Trialdy) ke repositori publik tanpa persetujuan publikasi tertulis & kesepakatan lisensi (`MIT`).
- **Blocker Integrasi Terbuka:** `blackbox_core` belum diterima dari Trialdy; atribusi tepat dual-IMU (Abraham vs Dzikra) belum dikonfirmasi; varian board ESP32-S3, pinout GPIO, Flash/PSRAM, topologi bus SPI/I2C, dan OLED fisik masih `TBD`.

---

## 4. Lingkungan Build, Pengujian & Aturan Keselamatan Hardware

- **Target & Framework:** `esp32s3` dengan **ESP-IDF v5.4.4** (`sdkconfig.defaults` menyetel `CONFIG_FATFS_FS_LOCK=16`, `CONFIG_FREERTOS_HZ=1000`, `CONFIG_ESP_MAIN_TASK_STACK_SIZE=6144`).
- **Perintah Uji & Build:**
  - Uji host & cross-compile: `powershell -NoProfile -ExecutionPolicy Bypass -File .\tests\run_tests.ps1`
  - Full build firmware: `idf.py build` (dari *ESP-IDF 5.4.4 PowerShell* di root proyek yang memuat `CMakeLists.txt`).
- **Aturan Keselamatan Hardware & Kejujuran Verifikasi:**
  - **Jangan pernah** mengarang pin GPIO fisik atau mem-flash hardware sebelum checklist di [`docs/07-HARDWARE-BRINGUP-CHECKLIST.md`](docs/07-HARDWARE-BRINGUP-CHECKLIST.md) terpenuhi.
  - `format_if_mount_failed` **wajib tetap `false`**; jangan pernah menambahkan kode auto-format SD card atau perintah destruktif.
  - Pisahkan secara tegas antara fakta kode, hasil host/mock test, hasil build ELF/BIN, dan status hardware fisik (`UNVERIFIED ON HARDWARE`). Jangan menyajikan log tanggal lama sebagai bukti kode yang baru diubah.

---

## 5. Alur Kerja Git, Dokumentasi & Efisiensi Token

- **Branch & Commit:** Lakukan perubahan terotorisasi di branch kerja yang ditugaskan (saat ini `feat/system-integration`) dengan *Conventional Commits* kecil dan terfokus. **Jangan** memodifikasi `main` atau `feat/blackbox-storage-hardening`, dan **jangan** menjalankan `push`, `pull`, `fetch`, `reset`, `rebase`, atau `amend` kecuali diminta eksplisit oleh pemilik repositori.
- **Kebersihan Repositori Publik:** Jangan pernah men-commit direktori `build/`, `sdkconfig` lokal, `.vscode/`, `.pio/`, kredensial, screenshot chat pribadi, path absolut lokal mesin pengembang, atau dokumen internal privat.
- **Kebijakan Pembaruan Dokumentasi & Batas Publikasi:** Setiap perubahan implementasi pada masa mendatang **wajib** memperbarui dokumen terkait secara konsisten: konteks AI ([`AI_CONTEXT.md`](AI_CONTEXT.md), [`docs/AI_READING_ROUTER.md`](docs/AI_READING_ROUTER.md), dan [`AI_PROMPTS.md`](AI_PROMPTS.md) bila alur berubah), materi belajar ([`docs/LEARNING_GUIDE.md`](docs/LEARNING_GUIDE.md), [`docs/CODE_WALKTHROUGH.md`](docs/CODE_WALKTHROUGH.md), [`docs/GLOSSARY.md`](docs/GLOSSARY.md)), dokumentasi API ([`README.md`](README.md), [`docs/02-KONTRAK-INTEGRASI.md`](docs/02-KONTRAK-INTEGRASI.md)), dan status verifikasi (`evidence/`, [`docs/03-PENGUJIAN-DAN-BUKTI.md`](docs/03-PENGUJIAN-DAN-BUKTI.md)). Gunakan **hanya path relatif di dalam repositori** (dilarang link keluar repo) agar unduhan `Download ZIP` bawaan GitHub tetap mandiri tanpa perlu membuat arsip ZIP terpisah. Bila ada workspace lokal di luar repositori, dokumentasi privat atau kode kontributor tanpa izin publikasi dilarang disinkronkan ke repositori ini.
- **Praktik Hemat Token:** Cari simbol/rentang baris terlebih dahulu sebelum membaca file penuh; gunakan rujukan file yang sudah ada alih-alih menduplikasi isi panjang; jangan membangun ulang firmware bila hanya mengubah dokumentasi.
