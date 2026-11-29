# START HERE — Pintu Masuk Cepat Embedded Event Black Box

Selamat datang di repositori **Embedded Event Black Box** (target **ESP32-S3**, **ESP-IDF v5.4.4**).  
Repositori ini berisi implementasi penuh komponen **`blackbox_storage`** (`components/blackbox_storage/`), *starter* minimal (`main/main.c`), suite pengujian host (`tests/`), bukti verifikasi (`evidence/`), dan dokumentasi teknis (`docs/`).

> **Penting sebelum mulai:**  
> - Pengujian fisik di board ESP32-S3 dan kartu microSD nyata masih berstatus **`UNVERIFIED ON HARDWARE`** (pin SPI default masih `GPIO_NUM_NC` / `-1`).  
> - Driver sensor IMU (`blackbox_imu_spi`, `blackbox_imu_i2c`) dan antarmuka (`blackbox_interface`) berada di *workbench* eksternal (tidak ada di arsip ZIP ini), sedangkan `blackbox_core` belum diterima.

---

## Pilih Rute Anda

### 1. Saya belum tahu apa-apa tentang sistem tertanam
Mulai dari konsep dasar sebelum membaca kode C:
1. [`docs/LEARNING_GUIDE.md`](docs/LEARNING_GUIDE.md) — kurikulum bertahap Level 1–6 (mikrokontroler, SPI/I2C, microSD/FATFS, FreeRTOS, HTTP, dan pengujian).
2. [`docs/GLOSSARY.md`](docs/GLOSSARY.md) — kamus ringkas istilah teknis proyek.
3. [`README.md`](README.md) — gambaran besar arsitektur sistem 5 modul.

### 2. Saya perlu memahami komponen `blackbox_storage`
Pelajari cara kerja penyimpanan `.TMP -> .CSV`, CRC-32, mutex, dan *reader lease*:
1. [`docs/06-BELAJAR-STORAGE.md`](docs/06-BELAJAR-STORAGE.md) — pengantar khusus Storage (SPI, SDSPI, FATFS, VFS).
2. [`docs/CODE_WALKTHROUGH.md`](docs/CODE_WALKTHROUGH.md) — penelusuran baris demi baris sesuai alur eksekusi.
3. [`components/blackbox_storage/README.md`](components/blackbox_storage/README.md) & [`components/blackbox_storage/include/blackbox_storage.h`](components/blackbox_storage/include/blackbox_storage.h).

### 3. Saya perlu mempresentasikan proyek ini
Siapkan penjelasan arsitektur, bukti uji, dan jawaban jujur tentang status hardware:
1. [`docs/04-HANDOFF-PRESENTASI.md`](docs/04-HANDOFF-PRESENTASI.md) — naskah presentasi & tanya-jawab.
2. [`docs/03-PENGUJIAN-DAN-BUKTI.md`](docs/03-PENGUJIAN-DAN-BUKTI.md) — tabel verifikasi & rujukan log bukti.
3. [`docs/00-PETA-KONTEKS.md`](docs/00-PETA-KONTEKS.md) — pemisahan bahan dosen vs rancangan kelompok.
4. Gunakan **Prompt 5** di [`AI_PROMPTS.md`](AI_PROMPTS.md) jika ingin latihan tanya-jawab dengan AI.

### 4. Saya perlu mem-build firmware & menjalankan pengujian
1. Ikuti panduan *ESP-IDF 5.4.4 PowerShell* di [`README.md`](README.md#memulai-di-windows-dengan-esp-idf-v544) (`idf.py set-target esp32s3` dan `idf.py build`).
2. Jalankan suite uji host & cross-compile di root proyek:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .\tests\run_tests.ps1
   ```
3. **Jangan jalankan `idf.py flash`** sebelum seluruh checklist keselamatan kelistrikan `3.3V` dan pinout GPIO di [`docs/07-HARDWARE-BRINGUP-CHECKLIST.md`](docs/07-HARDWARE-BRINGUP-CHECKLIST.md) terpenuhi.

### 5. Saya perlu mengintegrasikan komponen tim saya (`Core`, `IMU`, `Interface`)
1. [`TEAM_HANDOFF.md`](TEAM_HANDOFF.md) — panduan serah terima teknis `blackbox_storage`.
2. [`TEAM_MODULES.md`](TEAM_MODULES.md) — inventaris 5 modul tim, sumber kanonis, & izin kontributor.
3. [`docs/02-KONTRAK-INTEGRASI.md`](docs/02-KONTRAK-INTEGRASI.md) & [`docs/12-HARDWARE-AND-CONFIGURATION.md`](docs/12-HARDWARE-AND-CONFIGURATION.md) — kontrak API, memori, dan konfigurasi.
4. [`docs/08-SYSTEM-INTEGRATION-ROADMAP.md`](docs/08-SYSTEM-INTEGRATION-ROADMAP.md) & [`docs/05-KEPUTUSAN-DAN-PERTANYAAN.md`](docs/05-KEPUTUSAN-DAN-PERTANYAAN.md) — roadmap & blocker terbuka.

### 6. Saya ingin belajar menggunakan asisten AI (ChatGPT, Claude, Gemini, dll.)
1. Baca [`AI_CONTEXT.md`](AI_CONTEXT.md) (konteks proyek lengkap yang mandiri untuk AI) dan [`docs/AI_READING_ROUTER.md`](docs/AI_READING_ROUTER.md) (peta bacaan hemat konteks).
2. Pilih dan salin prompt siap pakai di [`AI_PROMPTS.md`](AI_PROMPTS.md) sesuai kebutuhan Anda.

---

## Urutan Baca Singkat yang Direkomendasikan
`START_HERE.md` → [`README.md`](README.md) → [`docs/LEARNING_GUIDE.md`](docs/LEARNING_GUIDE.md) → [`docs/CODE_WALKTHROUGH.md`](docs/CODE_WALKTHROUGH.md) → [`docs/03-PENGUJIAN-DAN-BUKTI.md`](docs/03-PENGUJIAN-DAN-BUKTI.md).

## Aturan Git & Keselamatan Singkat
- Branch integrasi tim aktif: `feat/system-integration` (jangan `git init` ulang; jangan commit `build/`, `sdkconfig`, `.vscode/`, kredensial, atau screenshot pribadi).
- `format_if_mount_failed` **wajib tetap `false`** (`bb_storage_init()` menolak `true`).
- Lihat [`AGENTS.md`](AGENTS.md) untuk aturan kerja lengkap asisten pengkodean dan [`source_refs/README.md`](source_refs/README.md) untuk tautan referensi resmi ESP-IDF v5.4.
