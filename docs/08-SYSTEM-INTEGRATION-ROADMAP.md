# 08 — Roadmap Integrasi Sistem (Phase 7 – Phase 15)

> **Status Dokumen:** Rencana kerja terkendali untuk evolusi bertahap repositori ini menjadi firmware terpadu **Embedded Event Black Box** (ESP32-S3 / ESP-IDF `v5.4.4` / FreeRTOS).  
> **Catatan Status Jujur:** **Phase 7** telah selesai (`PASS`). **Phase 8 / 8B** berstatus **`PARTIAL`** (hardening kedua driver IMU, suite uji regresi host *mocked* `9/9 PASS`, dan build/link ESP-IDF `v5.4.4` `esp32s3` selesai di workbench persisten `../imu_integration_workbench/`, sedangkan impor kode ke `components/` repositori publik tetap menunggu izin publikasi & atribusi kontributor). **Phase 9** berstatus **`PARTIAL`** (migrasi native ESP-IDF `v5.4.4`, lifecycle hardening, uji host `10/10 PASS`, dan build/link ELF selesai di workbench persisten `../interface_integration_workbench/`, sedangkan impor kode ke `components/` tetap menunggu izin publikasi Fakih). **Phase 10** berstatus **`PARTIAL`** (integrasi Storage–Interface nyata, unduhan HTTP CSV ber-chunk, dashboard responsif, kandidat opsional OLED SSD1306 via `driver/i2c_master.h`, prototipe *reader lease* eksperimental, uji host `16/16 PASS`, serta build gabungan 4+1 komponen ESP-IDF `v5.4.4` selesai di `../interface_integration_workbench/`, lihat [`11-STORAGE-INTERFACE-INTEGRATION.md`](11-STORAGE-INTERFACE-INTEGRATION.md); impor kode ke repo publik tetap menunggu izin kontributor). **Phase 11 hingga Phase 15 tetap berstatus `PLANNED / NOT COMPLETE`**.

---

## Ringkasan Peta Jalan Bertahap

```mermaid
flowchart LR
    P7["Phase 7\nMonorepo Prep\n[PASS]"] --> P8["Phase 8\nIMU Drivers\n[PARTIAL]"]
    P8 --> P9["Phase 9\nInterface Compat\n[PARTIAL]"]
    P9 --> P10["Phase 10\nInterface Features\n[PARTIAL]"]
    P10 --> P11["Phase 11\nHW & Config Align\n[PLANNED]"]
    P11 --> P12["Phase 12\nCore Integration\n[PLANNED]"]
    P12 --> P13["Phase 13\nSystem Verify\n[PLANNED]"]
    P13 --> P14["Phase 14\nHW Bring-Up\n[PLANNED]"]
    P14 --> P15["Phase 15\nFinal Docs & Release\n[PLANNED]"]
```

Rujukan pendamping: [`../TEAM_MODULES.md`](../TEAM_MODULES.md), [`../TEAM_HANDOFF.md`](../TEAM_HANDOFF.md), [`02-KONTRAK-INTEGRASI.md`](02-KONTRAK-INTEGRASI.md), [`05-KEPUTUSAN-DAN-PERTANYAAN.md`](05-KEPUTUSAN-DAN-PERTANYAAN.md), dan [`07-HARDWARE-BRINGUP-CHECKLIST.md`](07-HARDWARE-BRINGUP-CHECKLIST.md).

---

## Rincian Setiap Fase Integrasi

### Phase 7 — Persiapan Monorepo & Baseline Git (*Monorepo Preparation*) `[PASS]`

- **Tujuan (*Objective*):** Menyiapkan arsitektur Git (`feat/system-integration` di atas `feat/blackbox-storage-hardening`), memelihara kebersihan repositori publik, mendokumentasikan sumber kanonis tiap modul, dan menyusun roadmap integrasi tanpa menyentuh implementasi `blackbox_storage` maupun file kontributor eksternal.
- **Input:** Repositori `embedded-blackbox-storage-starter/` (HEAD `04eb57d`), hasil audit Phase 6 pada paket eksternal `blackbox_imu_sensors/` dan `blackbox_interface/`, serta [`../TEAM_HANDOFF.md`](../TEAM_HANDOFF.md).
- **Dependensi:** Tidak ada kode modul lain yang diimpor pada fase ini.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Branch lokal `feat/system-integration` dibuat dari `feat/blackbox-storage-hardening`.
  - Penambahan aturan `.gitignore` untuk artefak PlatformIO/biner (`.pio/`, `/sdkconfig.esp32*`, `*.bin`, `*.elf`, `*.map`).
  - Pembuatan [`../TEAM_MODULES.md`](../TEAM_MODULES.md) (versi di dalam repo) dan dokumen roadmap ini, serta tautan singkat di [`../README.md`](../README.md) dan [`../START_HERE.md`](../START_HERE.md).
- **Persyaratan Validasi:** Verifikasi ulang `idf.py build` (ESP-IDF `v5.4.4`, target `esp32s3`), eksekusi ulang `.\tests\run_tests.ps1` (8/8 host test) karena `.gitignore` berubah, cek integritas SHA-256 baseline Storage, dan verifikasi tautan Markdown.
- **Kriteria Selesai (*Completion Criteria*):** Branch `feat/system-integration` bersih dengan commit lokal Conventional Commits, baseline Storage tidak berubah 1 byte pun, seluruh dokumentasi & blocker tercatat jujur, dan tidak ada operasi remote Git.
- **Blocker:** Belum ada kode `blackbox_core` (Trialdy), pembagian kepemilikan Abraham vs Dzikra belum terkonfirmasi, dan izin publikasi kode kontributor eksternal belum dikunci.
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Konfirmasi izin publikasi GitHub publik dari Abraham, Dzikra, Fakih, dan Trialdy sebelum memasuki Phase 8.

---

### Phase 8 / 8B — Integrasi & Hardening Driver Sensor IMU (*IMU Driver Integration*) `[PARTIAL — Hardening & Build Workbench PASS; Impor Tertunda Izin]`

> Rincian perbaikan cacat sebelum-vs-sesudah, suite regresi host `9/9 PASS`, verifikasi build/ELF ESP-IDF `v5.4.4`, serta catatan workbench persisten (`imu_integration_workbench/`, workspace lokal eksternal — tidak termasuk dalam arsip ZIP) dicatat di [`09-IMU-DRIVER-INTEGRATION.md`](09-IMU-DRIVER-INTEGRATION.md).

- **Tujuan (*Objective*):** Mengimpor komponen `blackbox_imu_spi` (ADXL345) dan `blackbox_imu_i2c` (MPU6050) ke `components/` secara bersih tanpa menimpa `blackbox_storage`, lalu memverifikasi kompilasinya pada ESP-IDF `v5.4.4`.
- **Input:** Sumber kanonis eksternal `blackbox_imu_sensors/components/blackbox_imu_spi/` dan `blackbox_imu_sensors/components/blackbox_imu_i2c/` (hanya dua folder komponen ini).
- **Dependensi:** Phase 7 selesai; izin publikasi & kejelasan atribusi Abraham/Dzikra.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Salin `blackbox_imu_spi/` dan `blackbox_imu_i2c/` ke `components/`.
  - Pertahankan API publik (`bb_adxl345_*`, `bb_mpu6050_*`) sebisa mungkin; audit `init`/`deinit`, timeout, validasi pin, dan error handling.
  - Pastikan salinan lama `blackbox_storage` dari paket IMU **tidak pernah** disalin dan `main.c` harness IMU tidak menimpa `main/main.c`.
  - Uji build melalui harness terkontrol (bukan menambal atau memalsukan hasil hardware).
- **Persyaratan Validasi:** `idf.py build` (ESP-IDF `v5.4.4`, `esp32s3`) lulus 0 errors pada komponen Storage + kedua driver IMU; host regression test Storage (`8/8`) tetap PASS.
- **Kriteria Selesai (*Completion Criteria*):** Kedua komponen IMU terkompilasi bersih di ESP-IDF `v5.4.4`, memiliki header lisensi/atribusi yang disepakati, dan tidak menimbulkan regresi pada `blackbox_storage`.
- **Blocker:** Kepastian atribusi penulis (Abraham vs Dzikra), risiko duplikasi `blackbox_storage` usang (`6f490bd`), potensi warning/API drift ESP-IDF `v5.4.4`, dan izin publikasi.
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Konfirmasi kepemilikan sensor antara Abraham dan Dzikra, izin publikasi ke repo publik, serta konfirmasi apakah `WHO_AM_I` MPU6050 fisik (`0x68` vs klon) dan pin default sudah sesuai wiring tim.

---

### Phase 9 — Penyelarasan Kompatibilitas Interface (*Interface Compatibility*) `[PARTIAL — Migrasi & Build Workbench PASS; Impor Tertunda Izin]`

> Rincian perubahan CMake/Kconfig ke ESP-IDF `v5.4.4`, hardening lifecycle (`stop`/`deinit`, shared event loop, truncasi HTML), uji host `10/10 PASS`, verifikasi ELF, serta catatan workbench persisten (`interface_integration_workbench/`, workspace lokal eksternal — tidak termasuk dalam arsip ZIP) dicatat di [`10-INTERFACE-COMPATIBILITY.md`](10-INTERFACE-COMPATIBILITY.md).

- **Tujuan (*Objective*):** Mengimpor komponen `blackbox_interface` milik Fakih ke `components/blackbox_interface/` dan menyelaraskan dependensi CMake/SDK dari PlatformIO + ESP-IDF `6.1.0` ke proyek native ESP-IDF `v5.4.4`.
- **Input:** Sumber kanonis eksternal `blackbox_interface/components/blackbox_interface/`.
- **Dependensi:** Phase 8 selesai; konfirmasi Fakih mengenai migrasi versi ESP-IDF ke `v5.4.4`.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Salin hanya `components/blackbox_interface/` (abaikan `.pio/`, `.vscode/`, `sdkconfig.esp32-s3-devkitc-1`, dan `src/main.c`).
  - Perbarui `components/blackbox_interface/CMakeLists.txt` (rapikan campuran `esp_driver_gpio` vs `driver` lama sesuai ESP-IDF `v5.4.4`).
  - Audit inisialisasi Wi-Fi SoftAP, `esp_event_loop_create_default()` (tangani `ESP_ERR_INVALID_STATE` jika sudah dibuat Core), `nvs_enable`, GPIO LED, dan stack task UI FreeRTOS.
- **Persyaratan Validasi:** `idf.py build` pada ESP-IDF `v5.4.4` (`esp32s3`) berhasil me-link komponen `blackbox_interface` tanpa error API Wi-Fi/HTTPD/Netif.
- **Kriteria Selesai (*Completion Criteria*):** `blackbox_interface` terkompilasi penuh di proyek `idf.py` `v5.4.4` dan siap dihubungkan ke Storage serta Core.
- **Blocker:** Ketidakselarasan ESP-IDF `v5.4.4` vs `6.1.0`, tata letak PlatformIO `src/` vs `idf.py`, duplikasi `app_main()`, dan kebutuhan ukuran partisi app karena komponen Wi-Fi+HTTP besar (~813 KB pada build sebelumnya).
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Persetujuan Fakih untuk menargetkan ESP-IDF `v5.4.4` dan izin publikasi kode ke repositori GitHub publik.

---

### Phase 10 — Penyelesaian Fitur Interface (*Interface Feature Completion*) `[PARTIAL — Integrasi Workbench & Build Gabungan PASS; Impor Tertunda Izin]`

> Rincian integrasi Storage–Interface, validasi query & unduhan CSV ber-chunk, koordinasi lifetime berkas, kandidat opsional SSD1306 OLED, analisis memori/IRAM/partisi, serta hasil uji `16/16 PASS` di workbench persisten (`interface_integration_workbench/`, workspace lokal eksternal — tidak termasuk dalam arsip ZIP) dicatat di [`11-STORAGE-INTERFACE-INTEGRATION.md`](11-STORAGE-INTERFACE-INTEGRATION.md).

- **Tujuan (*Objective*):** Mengganti stub/simulasi pada `blackbox_interface` dengan integrasi nyata ke `blackbox_storage` dan driver OLED fisik (bila detail hardware OLED tersedia).
- **Input:** Komponen `blackbox_interface` hasil Phase 9 + kontrak integrasi pada [`02-KONTRAK-INTEGRASI.md`](02-KONTRAK-INTEGRASI.md) + komponen [`components/blackbox_storage/`](../components/blackbox_storage/README.md).
- **Dependensi:** Phase 9 selesai; kesepakatan kontrak HTTP/VFS dan alamat/pin OLED.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Tambahkan `REQUIRES blackbox_storage` di `components/blackbox_interface/CMakeLists.txt`.
  - Ganti stub `GET /download` dan perbaiki buffer HTML `root_get_handler` (`char html[512]` terlalu kecil) menggunakan listing dari `bb_storage_list_completed_events()`, validasi `bb_storage_is_completed_event_filename()`, serta stream `fopen("rb")` + `fstat()` / `httpd_resp_send_chunk()` (tanpa `opendir()`/`stat()` langsung pada `/sdcard`).
  - Batasi stream HTTP paralel `<= max_open_files - 1` dan tambahkan siklus cleanup (`bb_interface_deinit()` / penutupan file sebelum `bb_storage_deinit()`).
  - Integrasikan driver OLED SSD1306 I2C menggunakan `driver/i2c_master.h` (bukan `driver/i2c.h` lama) bila hardware OLED sudah dikonfirmasi.
- **Persyaratan Validasi:** Review kode konkurensi VFS/FATFS, uji kompilasi ESP-IDF `v5.4.4`, dan uji logika validasi nama berkas/endpoint.
- **Kriteria Selesai (*Completion Criteria*):** Tidak ada lagi stub download statis maupun simulasi log OLED saja (atau status OLED didokumentasikan jujur bila hardware OLED ditunda), serta seluruh aturan aman `vfs_fat.c` terpenuhi.
- **Blocker:** Belum ada driver OLED fisik, keterbatasan buffer HTML `512` byte, aturan sinkronisasi HTTP/VFS (`max_open_files`, `CONFIG_FATFS_FS_LOCK=16`), dan informasi alamat/bus OLED tim.
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Konfirmasi Fakih dan tim mengenai model/alamat OLED (`0x3C` SSD1306?), berbagi bus `I2C_NUM_0` dengan MPU6050 (`existing_bus`), serta skema endpoint `/download?file=...`.

---

### Phase 11 — Penyelarasan Hardware & Konfigurasi (`sdkconfig`) `[PLANNED]`

- **Tujuan (*Objective*):** Menyamakan seluruh konfigurasi papan ESP32-S3, peta GPIO, kepemilikan bus SPI/I2C, parameter FreeRTOS, FATFS, ukuran Flash, dan tabel partisi pada `sdkconfig.defaults` / `partitions.csv`.
- **Input:** Spesifikasi board ESP32-S3 fisik tim, datasheet/pinout modul sensor + microSD + OLED, serta [`07-HARDWARE-BRINGUP-CHECKLIST.md`](07-HARDWARE-BRINGUP-CHECKLIST.md).
- **Dependensi:** Phase 8–10 selesai atau keputusan hardware tim sudah dikunci.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Perbarui `sdkconfig.defaults`: pertahankan `CONFIG_FATFS_FS_LOCK=16`, `CONFIG_FATFS_LFN_HEAP=y`, `CONFIG_FREERTOS_HZ=1000`, `CONFIG_ESP_MAIN_TASK_STACK_SIZE=6144`, sesuaikan ukuran Flash (`4/8/16 MB`), PSRAM (bila ada), dan tabel partisi custom agar partisi aplikasi cukup (`>= 1.5–2 MB`) untuk Wi-Fi + HTTP + FATFS + Sensor + Core.
  - Tetapkan header/konfigurasi pin GPIO resmi tim (menghindari `22..25`, `26..37` jika Octal Flash/PSRAM, strapping `0/3/45/46`, USB `19/20`, UART0 `43/44`).
  - Tetapkan kepemilikan bus SPI (`SPI2_HOST` untuk microSD dan `SPI3_HOST` untuk ADXL345 direkomendasikan; atau skema bus bersama `max_transfer_sz >= 4000` + pull-up `SD_CS`) serta `I2C_NUM_0` untuk MPU6050 + OLED.
- **Persyaratan Validasi:** `idf.py reconfigure` dan `idf.py build` menghasilkan `sdkconfig` dan `partition-table.bin` yang konsisten, bebas konflik pin, dan ukuran app muat dalam partisi dengan margin aman.
- **Kriteria Selesai (*Completion Criteria*):** Peta pin dan `sdkconfig.defaults` disetujui seluruh tim dan lulus full build ESP-IDF `v5.4.4`.
- **Blocker:** Board ESP32-S3 fisik belum dikonfirmasi, pin GPIO Storage masih `GPIO_NUM_NC`, topologi SPI terpisah vs bersama belum diputuskan, dan beda `CONFIG_FREERTOS_HZ` (`1000` vs `100`) serta `CONFIG_FATFS_FS_LOCK` (`16` vs `0`).
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Seluruh tim wajib mengonfirmasi model board ESP32-S3 nyata (Flash/PSRAM), daftar pin GPIO wiring aktual, dan keputusan bus SPI terpisah vs bersama.

---

### Phase 12 — Integrasi Core (`blackbox_core`) & Entry Point Tunggal `[PLANNED]`

- **Tujuan (*Objective*):** Mengimpor implementasi `blackbox_core` milik Trialdy, menyatukan seluruh subsistem melalui satu `app_main()`, dan menghubungkan akuisisi sensor → *rolling buffer* → deteksi event → antrean Storage → pembaruan status Interface.
- **Input:** Sumber kode `blackbox_core` dari Trialdy + komponen hasil Phase 8–11.
- **Dependensi:** Phase 8–11 selesai dan kode Trialdy sudah diterima.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Tambahkan `components/blackbox_core/` dan satukan `main/main.c` menjadi satu entry point aplikasi gabungan (menghapus ketergantungan pada kode smoke-test starter sebagai aplikasi utama).
  - Audit penjadwalan task FreeRTOS (sampling 100 Hz deterministik memakai `vTaskDelayUntil()`, writer task prioritas lebih rendah dengan stack `>= 4096–6144 B`, queue event, serta mutex/akses tunggal per driver IMU).
  - Integrasikan konversi sampel `bb_adxl345_sample_t` & `bb_mpu6050_sample_t` ke `bb_storage_sample_t` (`mg`/`mdps`, konversi `int64_t` → `uint64_t` timestamp, `offset_ms`, `gyro = 0` untuk ADXL345).
  - Implementasikan kebijakan persistensi `event_id` antar-reboot (mis. via NVS atau pemindaian `bb_storage_list_completed_events()` agar tidak memicu `ESP_ERR_INVALID_STATE` karena ID bentrok).
  - Hubungkan pembaruan `bb_interface_update_status()` dari *state machine* Core.
- **Persyaratan Validasi:** Build firmware terpadu lulus 0 errors/warnings dan seluruh uji integrasi logika (jika tersedia host test Core/adapter) berjalan bersih.
- **Kriteria Selesai (*Completion Criteria*):** Hanya ada satu `app_main()`, seluruh 5 komponen terhubung melalui kontrak [`02-KONTRAK-INTEGRASI.md`](02-KONTRAK-INTEGRASI.md), dan firmware gabungan sukses di-link.
- **Blocker:** Kode sumber `blackbox_core` dari Trialdy belum tersedia; kebijakan persistensi `event_id` dan logika threshold/window pre+post event belum diterima.
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Pengiriman kode `blackbox_core` dari Trialdy, izin publikasi GitHub publik, serta kesepakatan ambang guncangan & persistensi `event_id`.

---

### Phase 13 — Verifikasi Sistem Terpadu (*System Verification*) `[PLANNED]`

- **Tujuan (*Objective*):** Memverifikasi firmware gabungan 5 komponen pada tingkat build, host regression test, pemakaian memori/stack, serta skenario error dan konkurensi sebelum menyentuh board fisik secara penuh.
- **Input:** Firmware terpadu hasil Phase 12.
- **Dependensi:** Phase 12 selesai.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Penyesuaian minor berdasarkan temuan audit memori, stack, ukuran partisi (`idf.py size` / `idf.py size-components`), serta penanganan error lintas modul.
  - Pembaruan log bukti uji perangkat lunak di `evidence/`.
- **Persyaratan Validasi:**
  - `idf.py build` penuh (`esp32s3`, ESP-IDF `v5.4.4`) lulus 0 errors.
  - `.\tests\run_tests.ps1` (`8/8` host test Storage + uji regresi tambahan bila ada) lulus 100%.
  - Audit statistik memori Flash/IRAM/DRAM dan alokasi stack seluruh task (`ui_task`, sampling task, writer task, `httpd`, Wi-Fi).
- **Kriteria Selesai (*Completion Criteria*):** Seluruh pemeriksaan kompilasi, regresi host, dan audit konkurensi/memori lulus dengan bukti tercatat.
- **Blocker:** Belum bisa dimulai sebelum Phase 12 selesai.
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Persetujuan tim terhadap batas ukuran biner/partisi dan parameter runtime FreeRTOS sebelum flashing.

---

### Phase 14 — Hardware Bring-Up & Uji End-to-End Fisik `[PLANNED]`

- **Tujuan (*Objective*):** Memverifikasi perilaku nyata seluruh sistem pada perangkat keras ESP32-S3 fisik menggunakan prosedur bertahap yang aman di [`07-HARDWARE-BRINGUP-CHECKLIST.md`](07-HARDWARE-BRINGUP-CHECKLIST.md).
- **Input:** Board ESP32-S3 terakit bersama ADXL345, MPU6050, modul microSD (kartu FAT32 lab), OLED SSD1306, LED, dan firmware hasil Phase 13.
- **Dependensi:** Phase 13 selesai; seluruh wiring 3.3V diverifikasi aman.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Kalibrasi parameter timing/SPI clock (`4–20 MHz`) atau ambang deteksi guncangan berdasarkan data sensor nyata jika ditemukan deviasi di perangkat keras.
  - Pencatatan hasil uji nyata (`PASS`/`FAIL`) serta metrik timing dan `uxTaskGetStackHighWaterMark` ke [`03-PENGUJIAN-DAN-BUKTI.md`](03-PENGUJIAN-DAN-BUKTI.md).
- **Persyaratan Validasi:**
  - Tahap A–C bring-up microSD (`bb_storage_self_test()`, tulis event N=3 & N=2000, verifikasi PC, uji negatif tanpa kartu/duplikat ID).
  - Uji baca fisik ADXL345 (`DEVID=0xE5`) dan MPU6050 (`WHO_AM_I`) pada 100 Hz.
  - Uji tampilan OLED/LED, koneksi Wi-Fi SoftAP, daftar file `.CSV` di web, dan unduhan penuh file `.CSV` yang lolos verifikasi CRC-32.
  - Uji *stress* penulisan SD sambil mengunduh lewat HTTP dan pembacaan sensor 100 Hz.
- **Kriteria Selesai (*Completion Criteria*):** Seluruh skenario *end-to-end* di perangkat keras nyata lulus dan metrik latensi/stack/error terdokumentasi jujur.
- **Blocker:** Ketersediaan perangkat keras fisik rakitan tim (ESP32-S3 + sensor + microSD + OLED).
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Seluruh fase ini wajib dijalankan langsung pada perangkat keras fisik tim.

---

### Phase 15 — Dokumentasi Akhir & Rilis Tim `[PLANNED]`

- **Tujuan (*Objective*):** Menyempurnakan seluruh dokumentasi, bukti verifikasi akhir, panduan reproduksibilitas, dan kesiapan rilis/presentasi sebelum pengguna melakukan sinkronisasi GitHub final.
- **Input:** Hasil Phase 13 & Phase 14 serta seluruh log bukti terukur.
- **Dependensi:** Phase 14 selesai.
- **Perubahan yang Diharapkan (*Expected Changes*):**
  - Pembaruan final [`../README.md`](../README.md), [`../TEAM_MODULES.md`](../TEAM_MODULES.md), [`../TEAM_HANDOFF.md`](../TEAM_HANDOFF.md), dan bukti uji di [`03-PENGUJIAN-DAN-BUKTI.md`](03-PENGUJIAN-DAN-BUKTI.md).
  - Penambahan berkas `LICENSE` tingkat root (selaras `SPDX-License-Identifier: MIT` dan atribusi komponen tim/upstream) serta langkah reproduksi build & demo yang bersih.
  - Persiapan penggabungan branch integrasi ke `main` melalui mekanisme review/PR yang dikendalikan langsung oleh pemilik repositori.
- **Persyaratan Validasi:** Audit final kebersihan repositori (nol rahasia/artefak build/jalur mesin pribadi), cek ulang seluruh tautan dokumentasi, dan verifikasi reproduksibilitas build dari *clean checkout*.
- **Kriteria Selesai (*Completion Criteria*):** Repositori siap dipresentasikan/dikumpulkan dengan riwayat Git bersih dan klaim verifikasi 100% berbasis bukti.
- **Blocker:** Bergantung pada penyelesaian seluruh fase sebelumnya dan keputusan final penggabungan branch oleh pengguna.
- **Tugas yang Memerlukan Hardware Fisik / Konfirmasi Tim:** Konfirmasi akhir seluruh anggota tim atas kredit kontribusi, dokumentasi demo, dan eksekusi push/PR/tag GitHub oleh pengguna.

---

## Matriks Blocker Integrasi Terbuka (*Open Integration Blockers*)

> Seluruh 18 poin di bawah berstatus **TERBUKA (*OPEN*)** pada akhir Phase 7 dan sengaja **tidak** diperbaiki di fase persiapan ini agar perubahan tetap terisolasi.

| No | Blocker / Masalah Teridentifikasi | Keparahan (*Severity*) | Fase Target Penyelesaian | Ringkasan Dampak & Catatan |
|---|---|---|---|---|
| 1 | Salinan lama `blackbox_storage` terbundel di paket IMU (`commit 6f490bd`) | **CRITICAL** | **Phase 8** | Risiko menimpa versi Storage terbaru yang sudah di-hardening; harus diabaikan saat impor IMU. |
| 2 | Ketidakselarasan versi ESP-IDF (`v5.4.4` Storage/IMU vs `v6.1.0` di `blackbox_interface`) | **HIGH** | **Phase 9** | Risiko perbedaan API driver/Wi-Fi/HTTP/VFS; tim perlu menyelaraskan target ke `v5.4.4`. |
| 3 | Tata letak proyek native ESP-IDF (`idf.py`) vs PlatformIO (`blackbox_interface`) | **MEDIUM** | **Phase 9** | `blackbox_interface` memakai `src/` + `platformio.ini`; impor komponen harus mengikuti struktur komponen ESP-IDF standar. |
| 4 | Banyak `app_main()` terpisah (Storage starter, IMU harness, Interface demo) | **HIGH** | **Phase 8 / 9 / 12** | Linker gagal jika lebih dari satu `app_main()` aktif; harus disatukan menjadi satu entry point milik Core. |
| 5 | Kode sumber `blackbox_core` (Trialdy) belum tersedia | **CRITICAL** | **Phase 12** | Tidak ada orkestrator FreeRTOS, *rolling buffer*, atau pemicu event di repositori maupun workspace. |
| 6 | Kepemilikan aktual sensor IMU (Abraham vs Dzikra) belum dikonfirmasi | **HIGH** | **Phase 8** | Paket Abraham memuat kedua driver (`ADXL345` & `MPU6050`), sedangkan peran Dzikra belum terkonfirmasi. |
| 7 | Driver OLED fisik belum diimplementasikan di `blackbox_interface` | **MEDIUM** | **Phase 10** | Tampilan OLED SSD1306 saat ini masih berupa simulasi `ESP_LOGI` ke serial. |
| 8 | Endpoint `GET /download` pada `blackbox_interface` masih stub statis | **HIGH** | **Phase 10** | Mengembalikan CSV dummy hardcoded alih-alih file event dari microSD. |
| 9 | Integrasi nyata `blackbox_storage` ↔ `blackbox_interface` belum ada | **HIGH** | **Phase 10** | Belum ada `REQUIRES blackbox_storage`, daftar `.CSV`, maupun kontrol konkurensi stream `vfs_fat.c`. |
| 10 | Alokasi pin GPIO fisik belum final | **HIGH** | **Phase 11** | Pin Storage masih `GPIO_NUM_NC` (`-1`), pin OLED belum ada, dan pin default IMU (`8–13`) & LED (`2`) belum divalidasi ke skematik board. |
| 11 | Kepemilikan bus `SPI2_HOST`/`SPI3_HOST` & latensi shared-bus belum diputuskan | **HIGH** | **Phase 11** | `blackbox_imu_spi` menyetel `max_transfer_sz=64` (terlalu kecil untuk Storage `>=4000`), Mode 3 vs 0, serta `poll_busy()` kartu SD. Bus terpisah sangat disarankan. |
| 12 | Kepemilikan & berbagi bus I2C (`MPU6050` + `OLED`) belum dikunci | **MEDIUM** | **Phase 10 / 11** | `blackbox_imu_i2c` memakai `driver/i2c_master.h` (`existing_bus`); OLED dilarang memakai `driver/i2c.h` lama dan perlu proteksi akses bersama. |
| 13 | Perbedaan tick rate FreeRTOS (`CONFIG_FREERTOS_HZ`: `1000` Storage vs `100` Interface) | **HIGH** | **Phase 11** | `100 Hz` membuat resolusi `vTaskDelay(10 ms)` hanya 1 tick (jitter tinggi untuk sampling 100 Hz); proyek gabungan wajib `1000`. |
| 14 | Perbedaan konfigurasi penguncian FATFS (`CONFIG_FATFS_FS_LOCK`: `16` vs `0`) | **HIGH** | **Phase 11** | `FS_LOCK=0` menonaktifkan reentrancy FatFs; proyek gabungan wajib membawa `CONFIG_FATFS_FS_LOCK=16` dari `sdkconfig.defaults`. |
| 15 | Kebutuhan ukuran Flash & tabel partisi app gabungan | **HIGH** | **Phase 11** | `blackbox_interface` saja menghasilkan `firmware.bin` `813 KB` pada partisi `1 MB` — tidak cukup untuk firmware terpadu 5 modul. |
| 16 | Mekanisme persistensi `event_id` antar-reboot belum ditentukan | **MEDIUM** | **Phase 12** | Storage menolak menimpa `E<id>.CSV` lama (`ESP_ERR_INVALID_STATE`), sementara Interface menyetel `nvs_enable = false` pada Wi-Fi. |
| 17 | Seluruh modul belum teruji pada perangkat keras fisik (`UNVERIFIED ON HARDWARE`) | **CRITICAL** | **Phase 14** | Kelistrikan 3.3V, kartu microSD, ADXL345, MPU6050, OLED, Wi-Fi, dan timing nyata belum pernah diukur di board ESP32-S3. |
| 18 | Izin eksplisit publikasi kode anggota tim di repositori GitHub publik | **CRITICAL** | **Phase 8 / 9 / 12** | Repositori `Legorvey/embedded-blackbox` bersifat publik; persetujuan Abraham, Dzikra, Fakih, dan Trialdy harus dikonfirmasi sebelum impor kode mereka. |
