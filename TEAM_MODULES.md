# Inventaris Modul Tim & Pemetaan Arsitektur Monorepo — Embedded Event Black Box

> **Dokumen ini berada di dalam repositori Git** (`https://github.com/Legorvey/embedded-blackbox.git`) pada branch integrasi `feat/system-integration` agar setiap anggota tim yang meng-*clone* repositori memperoleh peta modul, baseline, dan rencana impor yang utuh.  
> Untuk panduan serah terima teknis khusus komponen Storage, lihat [`TEAM_HANDOFF.md`](TEAM_HANDOFF.md). Untuk peta fase integrasi lengkap (Phase 7–15), lihat [`docs/08-SYSTEM-INTEGRATION-ROADMAP.md`](docs/08-SYSTEM-INTEGRATION-ROADMAP.md).

---

## 1. Gambaran Sistem Lima Modul

**Embedded Event Black Box** adalah prototipe sistem perekam kejadian gerak berbasis pemicu (*motion event recorder*) pada **ESP32-S3** dengan **ESP-IDF (`v5.4.4`)** dan **FreeRTOS**. Arsitektur target tim membagi firmware menjadi **5 komponen modular**:

1. **`blackbox_storage`** — Mount microSD (SDSPI + FATFS/VFS), serialisasi `CSV v1`, siklus atomik `.TMP -> .CSV`, integritas **IEEE 802.3 CRC-32**, serta listing aman.
2. **`blackbox_imu_spi`** — Akuisisi akselerometer 3-sumbu **ADXL345** via antarmuka **SPI**.
3. **`blackbox_imu_i2c`** — Akuisisi IMU 6-DOF **MPU6050** (akselerometer + giroskop + suhu) via antarmuka **I2C**.
4. **`blackbox_interface`** — Indikator lokal (LED/OLED), **Wi-Fi SoftAP**, dan **HTTP Web Server** untuk pantauan status serta unduhan file `.CSV`.
5. **`blackbox_core`** — Orkestrasi task/queue FreeRTOS, *rolling buffer* *pre/post-event*, logika deteksi event, *state machine*, dan entry point aplikasi gabungan.

---

## 2. Kepemilikan Modul: Terkonfirmasi vs Identifikasi Kode vs Belum Terkonfirmasi

| Anggota | Kategori Kepemilikan | Tanggung Jawab / Modul | Lokasi Saat Ini | Catatan Jujur |
|---|---|---|---|---|
| **Aditya** | **Terkonfirmasi** | **Storage** (`blackbox_storage`) | **Di dalam repositori ini:** [`components/blackbox_storage/`](components/blackbox_storage/README.md) | Implementasi lengkap, terverifikasi full build ESP-IDF `v5.4.4` (`esp32s3`) & 8/8 host test; hardware microSD fisik belum diuji. |
| **Trialdy** | **Terkonfirmasi** *(kode belum diterima)* | **Core** (`blackbox_core`) | *Belum tersedia di repositori maupun workspace eksternal* | Belum ada file sumber Core yang diterima dari Trialdy. |
| **Fakih** | **Terkonfirmasi** | **Interface** (`blackbox_interface`) | *Di luar repositori (staging workspace lokal tim)* | Proyek mandiri PlatformIO + ESP-IDF; Wi-Fi SoftAP, HTTP `GET /`, stub `/download`, & LED GPIO2 ada, namun OLED fisik & integrasi Storage belum selesai. |
| **Abraham** | **Teridentifikasi dari Kode Eksternal** *(pengirim paket IMU)* | Mengirimkan paket sensor berisi **`blackbox_imu_spi`** (ADXL345 SPI), **`blackbox_imu_i2c`** (MPU6050 I2C), *test harness* dual-IMU, dan salinan lama `blackbox_storage` | *Di luar repositori (staging workspace lokal tim)* | Pengiriman paket tidak membuktikan bahwa Abraham menulis kedua driver sensor sendirian tanpa kontribusi anggota lain. Pembagian aktual dengan Dzikra wajib dikonfirmasi. |
| **Dzikra** | **Belum Terkonfirmasi (*Pending Confirmation*)** | **Belum terkonfirmasi** | *Belum tersedia di repositori maupun workspace eksternal* | Tidak ada file terpisah atas nama Dzikra. Tidak boleh menetapkan salah satu driver sensor ke Dzikra sebagai fakta sebelum ada konfirmasi tim. |

---

## 3. Baseline Storage Saat Ini & Status Ketersediaan Modul

### Baseline Terverifikasi di Repositori Ini

Branch `feat/system-integration` dibuat langsung dari tip branch `feat/blackbox-storage-hardening` (commit `04eb57d`) agar seluruh hardening Storage, suite pengujian, bukti log, dan kontrak integrasi tetap utuh:

- **Komponen aktif:** [`components/blackbox_storage/`](components/blackbox_storage/README.md) ([`blackbox_storage.h`](components/blackbox_storage/include/blackbox_storage.h), [`blackbox_storage.c`](components/blackbox_storage/blackbox_storage.c), [`CMakeLists.txt`](components/blackbox_storage/CMakeLists.txt))
- **Konfigurasi target:** [`sdkconfig.defaults`](sdkconfig.defaults) (`CONFIG_IDF_TARGET="esp32s3"`, `CONFIG_FATFS_FS_LOCK=16`, `CONFIG_FATFS_LFN_HEAP=y`, `CONFIG_FREERTOS_HZ=1000`, `CONFIG_ESP_MAIN_TASK_STACK_SIZE=6144`)
- **Kontrak & bukti:** [`docs/02-KONTRAK-INTEGRASI.md`](docs/02-KONTRAK-INTEGRASI.md), [`evidence/phase11-reader-lease-host-test-log.txt`](evidence/phase11-reader-lease-host-test-log.txt) (9/9 host test Phase 11), [`evidence/build-and-test-log.txt`](evidence/build-and-test-log.txt) (full build & 8/8 historis), [`tests/run_tests.ps1`](tests/run_tests.ps1)

### Matriks Ketersediaan & Verifikasi Seluruh Modul

| Modul | Ada di Repo Git Ini? | File Diterima (Workspace Eksternal) | File Diinspeksi | Build ESP-IDF `v5.4.4` | Hardware Fisik (`esp32s3`) | Integrasi Sistem |
|---|---|---|---|---|---|---|
| **`blackbox_storage`** | **YA** | **YA** | **YA** | **PASS** *(0 warnings di baseline `2026-11-14`)* + **9/9 host test** *(Phase 11 `2026-11-29`)* | **`UNVERIFIED ON HARDWARE`** | **`PENDING`** |
| **`blackbox_imu_spi`** *(ADXL345)* | **BELUM** *(tertunda gerbang izin Phase 8B)* | **YA** | **YA** *(hardened di `imu_integration_workbench`)* | **PASS TERISOLASI** *(compile+link IDF `v5.4.4`, ELF OK, & 9/9 mocked host test di luar repo publik)* | **BELUM** | **BELUM** |
| **`blackbox_imu_i2c`** *(MPU6050)* | **BELUM** *(tertunda gerbang izin Phase 8B)* | **YA** | **YA** *(hardened di `imu_integration_workbench`)* | **PASS TERISOLASI** *(compile+link IDF `v5.4.4`, ELF OK, & 9/9 mocked host test; bug skala & wake-up delay diperbaiki di workbench)* | **BELUM** | **BELUM** |
| **`blackbox_interface`** *(SoftAP/HTTP/OLED)* | **BELUM** *(tertunda gerbang izin Phase 9–10)* | **YA** | **YA** *(integrasi Storage & OLED opsional di `interface_integration_workbench`)* | **PASS TERISOLASI** *(build gabungan 4+1 komponen IDF `v5.4.4`, `920,128` B, & `16/16` host test di luar repo publik)* | **BELUM** | **PASS TERISOLASI** *(Storage–HTTP di host; Core belum ada)* |
| **`blackbox_core`** *(Trialdy)* | **BELUM** *(Phase 12)* | **TIDAK** | **TIDAK** | **BELUM** | **BELUM** | **BELUM** |
| **Kontribusi Dzikra** | **BELUM** | **TIDAK** | **TIDAK** | **BELUM** | **BELUM** | **BELUM** |

---

## 4. Sumber Kanonis & Pemetaan Impor ke Monorepo

> **Aturan Keras Fase Persiapan (Phase 7):** Sumber komponen anggota lain **belum** disalin ke repositori ini. Tabel di bawah menetapkan sumber kanonis (*authoritative source*) dan tujuan masa depan agar tidak terjadi duplikasi komponen, masuknya kode lama, atau terbawanya artefak lokal.

| Modul | Sumber Kanonis (Relatif Workspace Tim) | Tujuan Target di Repositori Ini (Rencana Masa Depan) | Fase Impor | Catatan & Larangan Keras |
|---|---|---|---|---|
| **Storage** | **`components/blackbox_storage/` di dalam repositori ini** *(asal: `embedded-blackbox-storage-starter/components/blackbox_storage/`)* | [`components/blackbox_storage/`](components/blackbox_storage/README.md) *(sudah di tempat)* | **Baseline (Ada)** | **JANGAN PERNAH** menimpa atau mengimpor `blackbox_storage/` yang terbundel di folder paket IMU eksternal (`blackbox_imu_sensors/components/blackbox_storage/`), karena itu adalah salinan usang dari commit awal `6f490bd` sebelum hardening. |
| **ADXL345 SPI** | `blackbox_imu_sensors/components/blackbox_imu_spi/` | `components/blackbox_imu_spi/` *(belum ada)* | **Phase 8** | Impor hanya folder komponennya; **jangan** mengimpor `main/main.c` harness-nya ke `main/` repositori. |
| **MPU6050 I2C** | `blackbox_imu_sensors/components/blackbox_imu_i2c/` | `components/blackbox_imu_i2c/` *(belum ada)* | **Phase 8** | Impor hanya folder komponennya; verifikasi kompatibilitas `driver/i2c_master.h` di ESP-IDF `v5.4.4`. |
| **Interface** | `blackbox_interface/components/blackbox_interface/` | `components/blackbox_interface/` *(belum ada)* | **Phase 9–10** | Impor hanya folder komponennya; adaptasi dari PlatformIO/ESP-IDF `6.1.0` ke ESP-IDF `v5.4.4`. **Jangan** mengimpor `.pio/`, `.vscode/`, `sdkconfig.esp32-s3-devkitc-1`, atau `src/main.c`. |
| **Core** | Sumber `blackbox_core` dari Trialdy *(belum diterima)* | `components/blackbox_core/` + penyatuan `main/` *(belum ada)* | **Phase 12** | Tidak boleh membuat implementasi Core palsu sebelum kode asli Trialdy diterima. |

---

## 5. Rencana Struktur Monorepo Target *(Masa Depan — Belum Lengkap)*

> **Catatan:** Struktur di bawah adalah **target arsitektur setelah Phase 8–12 selesai**, bukan kondisi repositori saat ini. Saat ini baru `components/blackbox_storage/` yang berada di dalam `components/`. Nama direktori fisik lokal repositori (`embedded-blackbox-storage-starter/`) dipertahankan selama fase transisi agar tidak memutus konfigurasi atau riwayat Git.

```text
embedded-blackbox/                              (Saat ini di lokal: embedded-blackbox-storage-starter/)
├── components/
│   ├── blackbox_storage/                       <- [ADA] Sumber kanonis Storage (Aditya)
│   ├── blackbox_imu_spi/                       <- [RENCANA Phase 8] ADXL345 SPI
│   ├── blackbox_imu_i2c/                       <- [RENCANA Phase 8] MPU6050 I2C
│   ├── blackbox_interface/                     <- [RENCANA Phase 9-10] SoftAP, HTTP, LED/OLED
│   └── blackbox_core/                          <- [RENCANA Phase 12] Core FreeRTOS & detector (Trialdy)
├── main/
│   ├── CMakeLists.txt                          <- Saat ini: starter smoke test Storage
│   └── main.c                                  <- Saat ini: starter Storage; Phase 12: 1 app_main() terpadu
├── docs/                                       <- Dokumentasi teknis, kontrak, bring-up, & roadmap
├── tests/                                      <- Host unit/fault/concurrency tests
├── evidence/                                   <- Log build/test terverifikasi
├── CMakeLists.txt                              <- Root ESP-IDF project(embedded_blackbox)
├── sdkconfig.defaults                          <- Konfigurasi bersama ESP32-S3, FATFS, FreeRTOS, Partisi
├── README.md
├── START_HERE.md
├── TEAM_HANDOFF.md                             <- Handoff khusus komponen blackbox_storage
├── TEAM_MODULES.md                             <- Dokumen inventaris tim & monorepo (file ini)
└── AGENTS.md
```

### Urutan Impor Terkendali

1. **Phase 7 (Selesai):** Branch integrasi `feat/system-integration`, kebersihan `.gitignore`, `TEAM_MODULES.md`, dan [`docs/08-SYSTEM-INTEGRATION-ROADMAP.md`](docs/08-SYSTEM-INTEGRATION-ROADMAP.md) sambil menjaga baseline `blackbox_storage` 100% utuh.
2. **Phase 8 / 8B (`PARTIAL` — lihat [`docs/09-IMU-DRIVER-INTEGRATION.md`](docs/09-IMU-DRIVER-INTEGRATION.md)):** Hardening kedua driver IMU, suite uji regresi host *mocked* (`9/9 PASS`), dan build/link ESP-IDF `v5.4.4` (`esp32s3`) di workbench persisten luar repo (`../imu_integration_workbench/`) telah **PASS**; impor ke `components/` ditunda hingga izin publikasi & atribusi Abraham/Dzikra terkonfirmasi.
3. **Phase 9 (`PARTIAL` — lihat [`docs/10-INTERFACE-COMPATIBILITY.md`](docs/10-INTERFACE-COMPATIBILITY.md)):** Migrasi CMake/Kconfig ke native ESP-IDF `v5.4.4`, lifecycle hardening (`stop`/`deinit`, shared event loop, truncasi HTML), uji host *mocked* (`10/10 PASS`), dan build/link ELF (`esp32s3`) selesai di workbench persisten luar repo (`../interface_integration_workbench/`); impor ke `components/` ditunda hingga izin publikasi & lisensi Fakih terkonfirmasi.
4. **Phase 10 (`PARTIAL` — lihat [`docs/11-STORAGE-INTERFACE-INTEGRATION.md`](docs/11-STORAGE-INTERFACE-INTEGRATION.md)):** Integrasi nyata `blackbox_interface` ↔ `blackbox_storage` (listing terbatas, validasi query ketat, streaming CSV ber-chunk, `quiesce_storage`), kandidat opsional SSD1306 OLED (`driver/i2c_master.h`, default nonaktif), prototipe *reader lease* eksperimental, uji host `16/16 PASS`, dan build gabungan ESP-IDF `v5.4.4` selesai di `../interface_integration_workbench/`; impor ke `components/` tetap menunggu izin kontributor.
5. **Phase 11:** Kunci konfigurasi hardware (varian board ESP32-S3, peta GPIO, kepemilikan `SPI2_HOST`/`SPI3_HOST` & `I2C_NUM_0`, `CONFIG_FREERTOS_HZ=1000`, `CONFIG_FATFS_FS_LOCK=16`, ukuran Flash & tabel partisi).
6. **Phase 12:** Impor `blackbox_core` dari Trialdy dan satukan `main/main.c` menjadi satu `app_main()`.
7. **Phase 13–15:** Verifikasi sistem penuh, *hardware bring-up* bertahap ([`docs/07-HARDWARE-BRINGUP-CHECKLIST.md`](docs/07-HARDWARE-BRINGUP-CHECKLIST.md)), dokumentasi akhir, dan sinkronisasi GitHub oleh pemilik repo.

---

## 6. Kebersihan Repositori Publik & Izin Kontributor

Karena repositori GitHub (`https://github.com/Legorvey/embedded-blackbox.git`) bersifat **publik**, seluruh fase impor wajib mematuhi aturan berikut:

1. **Persetujuan Publikasi Kontributor:** Sebelum mengimpor kode milik Abraham, Dzikra, Fakih, atau Trialdy pada Phase 8–12, pastikan masing-masing pemilik modul menyetujui publikasi kode mereka di repositori publik serta menyepakati lisensi proyek (`SPDX-License-Identifier: MIT` atau lisensi resmi tim).
2. **Larangan Impor Artefak Mesin Lokal:** Jangan pernah meng-commit `.pio/`, `.vscode/`, `build/`, `sdkconfig` lokal, `sdkconfig.esp32*`, `*.bin`, `*.elf`, `*.map`, PDF materi kuliah, atau screenshot chat pribadi.
3. **Kredensial & Konfigurasi Wi-Fi SoftAP:** Nilai SoftAP di `blackbox_interface` saat ini bersifat prototipe lokal demonstrasi; sebelum rilis akhir, pertimbangkan memindahkannya ke opsi `Kconfig` atau `sdkconfig` non-sensitif dan pastikan tidak ada kredensial jaringan pribadi/kampus yang masuk ke kode sumber.
4. **Kejujuran Status Verifikasi:** Semua dokumen harus memisahkan secara tegas antara kode yang baru diterima, build ESP-IDF yang sukses, host unit test, dan pengujian perangkat keras fisik (`UNVERIFIED ON HARDWARE`). Lihat [`docs/05-KEPUTUSAN-DAN-PERTANYAAN.md`](docs/05-KEPUTUSAN-DAN-PERTANYAAN.md) untuk daftar pertanyaan terbuka ke seluruh anggota tim.
