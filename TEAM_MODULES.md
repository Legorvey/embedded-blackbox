# Inventaris Modul Tim & Pemetaan Kontribusi â€” Embedded Event Black Box

> **Workspace Induk:** `Black Box/` *(bukan proyek ESP-IDF gabungan dan bukan repositori Git induk; hanya tempat koordinasi arsitektur antar-kontribusi anggota tim).*  
> **Dokumen ini terpisah dari [`TEAM_HANDOFF.md`](./TEAM_HANDOFF.md)** yang khusus mendokumentasikan serah terima komponen `blackbox_storage`.  
> **Navigasi Tim Terstruktur:** Lihat juga [`docs/team/README.md`](./docs/team/README.md) dan [`docs/INDEX.md`](./docs/INDEX.md).  
> **Tanggal Audit:** 29 November 2026 (Diperbarui Phase 11F)

---

## 1. Gambaran Umum Proyek

**Embedded Event Black Box** adalah prototipe sistem perekam kejadian gerak (*motion event recorder*) berbasis mikrokontroler **ESP32-S3** (ESP-IDF + FreeRTOS) yang memantau sensor inersia secara periodik, mendeteksi guncangan/benturan, merekam jendela sampel *pre-event* dan *post-event* ke kartu **microSD** dalam format CSV ber-CRC-32, serta menyediakan pemantauan status dan pengunduhan log melalui antarmuka lokal dan **Wi-Fi SoftAP + HTTP**.

Secara arsitektur tim, sistem dibagi menjadi **5 tanggung jawab modul utama**:

1. **Storage (`blackbox_storage`)** â€” microSD melalui SDSPI, FATFS, dan VFS.
2. **Core (`blackbox_core`)** â€” orkestrasi FreeRTOS, penjadwalan, *rolling buffer*, deteksi event, dan *state machine*.
3. **Interface (`blackbox_interface`)** â€” OLED/LED indikator lokal, Wi-Fi SoftAP, dan HTTP Web Server.
4. **Sensor MPU6050 I2C (`blackbox_imu_i2c`)** â€” akuisisi akselerometer + giroskop 6-DOF via I2C.
5. **Sensor ADXL345 SPI (`blackbox_imu_spi`)** â€” akuisisi akselerometer 3-sumbu via SPI.

---

## 2. Matriks Tanggung Jawab 5 Anggota Tim

| Anggota | Status Penugasan | Tanggung Jawab / Modul | Lokasi di Workspace | Catatan Fakta |
|---|---|---|---|---|
| **Aditya** | **Terkonfirmasi** | **Storage** â€” microSD, SDSPI, FATFS, VFS (`blackbox_storage`) | [``](./README.md) | Repositori Git aktif pada branch `feat/system-integration` (`9/9` host test Phase 11 PASS). |
| **Trialdy** | **Terkonfirmasi** *(file belum diterima)* | **Core** â€” FreeRTOS, scheduler, deteksi event, *rolling buffer* (`blackbox_core`) | *Belum tersedia di workspace* | Belum ada file sumber atau repositori Core yang diterima. |
| **Fakih** | **Terkonfirmasi** | **Interface** â€” OLED/LED, Wi-Fi SoftAP, HTTP Server (`blackbox_interface`) | `blackbox_interface/platformio.ini` *(local-only, git-ignored)* | Proyek PlatformIO + ESP-IDF; SoftAP/HTTP-stub/LED sudah ada, OLED fisik & integrasi SD masih stub/simulasi. |
| **Abraham** | **Teridentifikasi dari Kode Sumber** *(pengirim `components/` & `main/`)* | **Sensor IMU Dual-Bus (`blackbox_imu_spi` ADXL345 SPI + `blackbox_imu_i2c` MPU6050 I2C)** + *test harness* `main/` + salinan lama `blackbox_storage` | `blackbox_imu_sensors/MODULE_INFO.md` *(local-only, git-ignored)* | File diterima dari Abraham melalui chat grup tim; berisi **kedua** driver sensor (`ADXL345` & `MPU6050`). Pembagian aktual dengan Dzikra masih perlu dikonfirmasi. |
| **Dzikra** | **Belum Terkonfirmasi (*Pending Confirmation*)** | **Belum terkonfirmasi** *(kemungkinan hipotesis: salah satu tanggung jawab sensor â€” mis. MPU6050 atau ADXL345 â€” atau kolaborasi dengan Abraham)* | *Belum tersedia di workspace* | **Tidak ada file terpisah atas nama Dzikra.** Karena paket Abraham sudah memuat kedua driver sensor, kepemilikan aktual Dzikra tidak boleh diasumsikan sebagai fakta sebelum dikonfirmasi. |

---

## 3. Kepemilikan Modul: Terkonfirmasi vs Identifikasi Kode vs Asumsi

1. **Penugasan Terkonfirmasi (Confirmed):**
   - **Aditya** â†’ `blackbox_storage` (microSD / SDSPI / FATFS / VFS).
   - **Trialdy** â†’ `blackbox_core` (FreeRTOS, scheduler, deteksi event, buffering).
   - **Fakih** â†’ `blackbox_interface` (OLED/LED, Wi-Fi SoftAP, HTTP).
2. **Identifikasi Berbasis Kode Sumber (Source-Code-Based Identification):**
   - Paket yang diterima dari **Abraham** (`blackbox_imu_sensors/`) secara nyata mengimplementasikan **dua** komponen sensor sekaligus: **`blackbox_imu_spi`** (ADXL345 SPI) dan **`blackbox_imu_i2c`** (MPU6050 I2C), ditambah *test harness* `main/main.c` (`TEST_IMU`) dan salinan lama `blackbox_storage` (identik 100% dengan commit awal Aditya `6f490bd`).
3. **Asumsi yang Belum Terkonfirmasi (Unconfirmed Assumptions):**
   - Hipotesis bahwa Abraham dan Dzikra masing-masing memegang satu sensor (`ADXL345` vs `MPU6050`) **belum terbukti** karena paket yang dikirim Abraham berisi keduanya. Apakah Dzikra berkontribusi pada salah satu driver tersebut, menulis ulang/menguji di tempat terpisah, atau mengambil sub-tugas lain wajib dikonfirmasi langsung ke Abraham dan Dzikra.

---

## 4. Struktur Workspace Terorganisir Aktual

```text
Black Box/                                      <- Repositori Git kanonis & proyek ESP-IDF v5.4.4 (`feat/system-integration`)
├── .git/                                       <- SATU-SATUNYA batas repositori Git di workspace ini
├── .vscode/
│   └── settings.json                           <- Pengaturan lokal ESP-IDF v5.4.4 & CMake (git-ignored)
├── CMakeLists.txt                              <- project(embedded_blackbox)
├── sdkconfig.defaults                          <- ESP32-S3, FATFS_FS_LOCK=16, FREERTOS_HZ=1000
├── TEAM_MODULES.md                             <- Dokumen inventaris tim terpusat (file ini)
├── TEAM_HANDOFF.md                             <- Panduan serah terima tim & integrasi
├── components/blackbox_storage/                <- Sumber Storage kanonis TERVERIFIKASI (Milik Aditya)
├── main/                                       <- Starter entrypoint ESP-IDF (`app_main`)
├── tests/ & evidence/                          <- Host unit test (9/9 PASS) & log verifikasi
├── docs/                                       <- 13 domain dokumentasi terstruktur (publik-aman)
â”‚   â”œâ”€â”€ evidence/                               <- Log build ESP-IDF v5.4.4 & contoh CSV
â”‚   â”œâ”€â”€ main/                                   <- Starter smoke test Storage (pin GPIO_NUM_NC)
â”‚   â””â”€â”€ tests/                                  <- 8/8 host unit/fault/concurrency tests
â”œâ”€â”€ blackbox_imu_sensors/                       <- [NON-GIT] Kiriman asli Abraham (dipertahankan utuh tanpa modifikasi)
â”‚   â”œâ”€â”€ MODULE_INFO.md                          <- Audit teknis, bukti kode, & verifikasi SHA-256
â”‚   â”œâ”€â”€ components/
â”‚   â”‚   â”œâ”€â”€ blackbox_imu_i2c/                   <- Driver MPU6050 I2C asli
â”‚   â”‚   â”œâ”€â”€ blackbox_imu_spi/                   <- Driver ADXL345 SPI asli
â”‚   â”‚   â””â”€â”€ blackbox_storage/                   <- Salinan LAMA commit 6f490bd (JANGAN dipakai saat integrasi!)
â”‚   â””â”€â”€ main/                                   <- Test harness dual-IMU 100 Hz (TEST_IMU, tanpa root CMakeLists.txt)
â”œâ”€â”€ imu_integration_workbench/                  <- [NON-GIT] Workbench persisten Phase 8B (hardening + 9/9 host test + IDF v5.4.4 verify)
â”‚   â”œâ”€â”€ README.md                               <- Panduan reproduksi & langkah impor resmi
â”‚   â”œâ”€â”€ components/
â”‚   â”‚   â”œâ”€â”€ blackbox_imu_i2c/                   <- Driver MPU6050 I2C ter-hardening
â”‚   â”‚   â””â”€â”€ blackbox_imu_spi/                   <- Driver ADXL345 SPI ter-hardening
â”‚   â”œâ”€â”€ tests/                                  <- Suite regresi host mocked permanen (run_imu_tests.ps1: 9/9 PASS)
â”‚   â””â”€â”€ esp_idf_verify/                         <- Aplikasi verifikasi compile/link ESP-IDF v5.4.4 (esp32s3) + Storage kanonis
â””â”€â”€ blackbox_interface/                         <- [NON-GIT] Proyek PlatformIO + ESP-IDF milik Fakih
    â”œâ”€â”€ platformio.ini                          <- env:esp32-s3-devkitc-1, framework = espidf
    â”œâ”€â”€ CMakeLists.txt                          <- project(blackbox_interface)
    â”œâ”€â”€ sdkconfig.esp32-s3-devkitc-1            <- Konfigurasi ter-generate dengan ESP-IDF 6.1.0!
    â”œâ”€â”€ .pio/build/esp32-s3-devkitc-1/          <- Artefak build PlatformIO lokal (firmware.bin 813.136 B)
    â”œâ”€â”€ components/blackbox_interface/          <- Komponen SoftAP, HTTP stub, LED GPIO2, ui_task
    â””â”€â”€ src/                                    <- main.c pemanggil demo + CMakeLists.txt (GLOB_RECURSE)
```

---

## 5. Status Ketersediaan & Verifikasi Kontribusi

| Modul / Kontributor | File Diterima | File Diinspeksi | Build Terverifikasi | Hardware Terverifikasi | Integrasi Terverifikasi | Catatan Jujur |
|---|---|---|---|---|---|---|
| **Storage (`blackbox_storage`)** â€” Aditya | **YA** | **YA** | **PASS** *(ESP-IDF v5.4.4 `esp32s3` + 8/8 host test)* | **BELUM** *(pin starter `GPIO_NUM_NC`, belum ada microSD/ESP32-S3 fisik)* | **BELUM** | Paling matang & terdokumentasi; siap diintegrasikan setelah pin GPIO board ditetapkan. |
| **IMU SPI (`blackbox_imu_spi` â€” ADXL345)** â€” Abraham | **YA** | **YA** | **PASS TERISOLASI** *(workbench Phase 8B: IDF `v5.4.4` `esp32s3` + `9/9` host test)* | **BELUM** | **BELUM** *(menunggu izin publikasi & atribusi)* | Sumber asli di `blackbox_imu_sensors/` utuh; versi hardened berada di `imu_integration_workbench/`. |
| **IMU I2C (`blackbox_imu_i2c` â€” MPU6050)** â€” Abraham | **YA** | **YA** | **PASS TERISOLASI** *(workbench Phase 8B: IDF `v5.4.4` `esp32s3` + `9/9` host test)* | **BELUM** | **BELUM** *(menunggu izin publikasi & atribusi)* | Bug validasi skala & jeda wake-up diperbaiki di `imu_integration_workbench/`. |
| **Interface (`blackbox_interface`)** â€” Fakih | **YA** | **YA** | **PASS TERISOLASI** *(workbench Phase 10: build gabungan IDF `v5.4.4` `esp32s3` + `16/16` host test)* | **BELUM** | **PASS TERISOLASI** *(Storageâ€“HTTP & OLED di workbench; menunggu izin publikasi)* | Sumber asli di `blackbox_interface/` utuh; integrasi Storage, unduhan CSV ber-chunk, & kandidat OLED opsional berada di `interface_integration_workbench/`. |
| **Core (`blackbox_core`)** â€” Trialdy | **TIDAK** | **TIDAK** | **BELUM** | **BELUM** | **BELUM** | Belum diterima di workspace; menjadi penghubung utama seluruh modul. |
| **Kontribusi Dzikra** | **TIDAK** | **TIDAK** | **BELUM** | **BELUM** | **BELUM** | Belum ada file terpisah maupun konfirmasi tanggung jawab aktual. |

---

## 6. Deskripsi Setiap Modul yang Tersedia

### A. `blackbox_storage` â€” Aditya ([``](./README.md))
- **Fungsi Terimplementasi:** Mount microSD via SDSPI + FATFS/VFS (`format_if_mount_failed = false`), penulisan event atomik dua tahap (`E<7-hex>.TMP` â†’ `fflush`/`fsync`/`fclose` â†’ `rename` ke `.CSV`), format `CSV v1` deterministik *fixed-point* (`mg`/`mdps`, maks 2048 sampel) dengan **IEEE 802.3 CRC-32**, parser verifikasi ketat (`bb_storage_verify_event_file`), listing aman (`bb_storage_list_completed_events`, `bb_storage_is_completed_event_filename`), self-test non-destruktif (`BBTEST00`), mutex statis FreeRTOS, dan pembacaan status atomik *lock-free* (`bb_storage_get_status`).
- **Keterbatasan:** Tidak membuat task FreeRTOS sendiri; pin default `GPIO_NUM_NC` (`-1`).

### B. `blackbox_imu_sensors` â€” Abraham (`blackbox_imu_sensors/MODULE_INFO.md` *(local-only, git-ignored)*)
- **`blackbox_imu_spi` (ADXL345 SPI):** Inisialisasi & baca ADXL345 pada SPI Mode 3 (`2 MHz`, `DEVID=0xE5`, `100 Hz`, `FULL_RES Â±16g` = `256 LSB/g`), output `bb_adxl345_sample_t` (`int64_t timestamp_us`, `int32_t accel_x/y/z_mg`). Mendukung `manage_spi_bus` (`true`/`false`), default `SPI3_HOST` (MOSI=11, MISO=13, SCLK=12, CS=10).
- **`blackbox_imu_i2c` (MPU6050 I2C):** Inisialisasi & baca 14-byte burst MPU6050 memakai `driver/i2c_master.h` (`100 Hz` via DLPF=3 & SMPLRT_DIV=9, default `Â±8g` & `Â±500 dps`), output `bb_mpu6050_sample_t` (`int64_t timestamp_us`, `int32_t accel_*_mg`, `int32_t gyro_*_mdps`, `int16_t temp_c_x100`). Mendukung `manage_i2c_bus` + `existing_bus` untuk berbagi bus I2C, default `I2C_NUM_0` (SDA=8, SCL=9, addr `0x68`, 400 kHz).
- **`blackbox_storage` (Salinan Terbundel):** Salinan lama dari commit awal Aditya `6f490bd` yang **harus diabaikan** saat integrasi karena belum memuat perbaikan hardening `b3db0ff`â€“`f1e4084`.
- **`main/`:** Program uji polling dual-IMU 100 Hz (`TEST_IMU`); tidak memiliki root `CMakeLists.txt` atau `sdkconfig`.

### C. `blackbox_interface` â€” Fakih (`blackbox_interface/components/blackbox_interface/include/blackbox_interface.h` *(local-only, git-ignored)*)
- **Status Proyek:** Proyek mandiri PlatformIO (`framework = espidf`, `board = esp32-s3-devkitc-1`, `sdkconfig` ter-generate dengan **ESP-IDF 6.1.0**), bukan repositori Git.
- **Fungsi yang Benar-Benar Terimplementasi di `blackbox_interface/components/blackbox_interface/blackbox_interface.c` *(local-only, git-ignored)*:**
  - **Wi-Fi SoftAP:** AP-only (`BB_WIFI_SSID = "BlackBox_ESP32S3"`, `BB_WIFI_PASS = "blackbox123"`, WPA2-PSK, channel 1, maks 2 klien, `nvs_enable = false`, `WIFI_STORAGE_RAM`), melacak `ap_active` & `connected_clients` via `WIFI_EVENT`.
  - **HTTP Server (`esp_http_server`):** `max_uri_handlers = 4`, melayani:
    - `GET /`: halaman HTML dinamis menampilkan `state`, `imu_i2c_ok`, `imu_spi_ok`, `sd_ok`, `event_count`, dan tautan `/download`.
    - `GET /download`: **MASIH STUB** â€” mengembalikan string CSV statis `"timestamp_ms,state,event_count\n0,IDLE,0\n"` (`blackbox_log.csv`), belum membaca file dari microSD/Storage.
  - **GPIO LED Indikator:** `BB_LED_GPIO = GPIO_NUM_2` (menyala terus saat `RECORDING`, berkedip tiap 1 s saat `IDLE`/`FAULT`).
  - **FreeRTOS UI Task & Sinkronisasi:** task `"ui_task"` (stack 4096 B, prioritas 2, periode 1000 ms) dan spinlock `portMUX_TYPE s_lock` untuk `bb_interface_update_status()` / `bb_interface_get_status()`.
- **Fungsi yang Belum Terimplementasi:**
  - **OLED Fisik (SSD1306 I2C):** **Belum ada driver I2C/OLED**; tampilan 3 baris OLED masih disimulasikan lewat `ESP_LOGI(TAG, "[OLED] STATE:%s | AP:%s (%u) | EVT:%lu", ...)`.
  - **Integrasi Storage & `deinit()`:** Tidak ada dependensi CMake ke `blackbox_storage`, tidak ada daftar berkas `.CSV`, dan belum ada fungsi `bb_interface_deinit()` / `httpd_stop()`.

---

## 7. Daftar File Penting & Tautan Dokumentasi

| Peran / Topik | File / Dokumen | Tujuan |
|---|---|---|
| **Inventaris Tim (Root)** | [`TEAM_MODULES.md`](./TEAM_MODULES.md) | Peta tanggung jawab, status modul, dan audit kompatibilitas |
| **Audit Modul Sensor (Abraham)** | `blackbox_imu_sensors/MODULE_INFO.md` *(local-only, git-ignored)* | Bukti kode ADXL345 & MPU6050, API, serta batas verifikasi |
| **Header ADXL345 SPI** | `blackbox_imu_sensors/components/blackbox_imu_spi/include/blackbox_imu_spi.h` *(local-only, git-ignored)* | API publik `bb_adxl345_*`, config, struct sampel `mg` |
| **Header MPU6050 I2C** | `blackbox_imu_sensors/components/blackbox_imu_i2c/include/blackbox_imu_i2c.h` *(local-only, git-ignored)* | API publik `bb_mpu6050_*`, `existing_bus`, struct sampel `mg`/`mdps` |
| **Serah Terima Storage (Aditya)** | [`TEAM_HANDOFF.md`](./TEAM_HANDOFF.md) | Ringkasan verifikasi Storage, file yang disalin, dan langkah tim |
| **Kontrak Integrasi Storage** | [`docs/02-KONTRAK-INTEGRASI.md`](./docs/architecture/data-contracts.md) | Skema `bb_event_record_t`, `vfs_fat.c` rules, dan kepemilikan bus SPI |
| **Keputusan & Pertanyaan Terbuka** | [`docs/05-KEPUTUSAN-DAN-PERTANYAAN.md`](./docs/decisions/decision-log.md) | Log keputusan teknis dan pertanyaan terbuka tim |
| **Checklist Bring-Up Hardware** | [`docs/07-HARDWARE-BRINGUP-CHECKLIST.md`](./docs/hardware/hardware-bringup.md) | Keselamatan 3.3V, pemilihan pin ESP32-S3, dan prosedur uji microSD |
| **Header Publik Storage (Terbaru)** | [`blackbox_storage.h`](./components/blackbox_storage/include/blackbox_storage.h) | Definisi API, struct event/sampel, dan batasan buffer |
| **Konfigurasi Defaults Storage** | [`sdkconfig.defaults`](./sdkconfig.defaults) | Setting `CONFIG_FATFS_FS_LOCK=16`, `LFN_HEAP`, `FREERTOS_HZ=1000` |
| **Header Publik Interface (Fakih)** | `blackbox_interface/components/blackbox_interface/include/blackbox_interface.h` *(local-only, git-ignored)* | API `bb_interface_init/start/update_status/get_status` |
| **Konfigurasi PlatformIO Interface** | `blackbox_interface/platformio.ini` *(local-only, git-ignored)* | Konfigurasi environment `esp32-s3-devkitc-1` (`espidf`) |

---

## 8. Ketergantungan Integrasi Antar-Modul

```mermaid
flowchart LR
    I2C["blackbox_imu_i2c\n(MPU6050 I2C)\n[Kode Ada, Belum Build]"] -->|"bb_mpu6050_sample_t\n(mg, mdps, us)"| CORE["blackbox_core\n(Trialdy)\n[BELUM DITERIMA]"]
    SPI["blackbox_imu_spi\n(ADXL345 SPI)\n[Kode Ada, Belum Build]"] -->|"bb_adxl345_sample_t\n(mg, us)"| CORE
    CORE -->|"bb_event_record_t\n(Queue -> Writer Task)"| STOR["blackbox_storage\n(Aditya)\n[Build & Host Test PASS]"]
    STOR -->|"SDSPI + FATFS/VFS"| SD[("microSD FAT32\n[Belum Uji Fisik]")]
    CORE -->|"bb_interface_status_t"| IFACE["blackbox_interface\n(Fakih)\n[SoftAP/HTTP Stub, OLED Simulasi]"]
    STOR -.->|"list_completed_events(),\nis_completed_event_filename(),\nget_status()"| IFACE
```

- **Sensors â†’ Core:** Core menginisialisasi kedua sensor, menjalankan task akuisisi `100 Hz` (`vTaskDelayUntil`), mengonversi `bb_adxl345_sample_t` & `bb_mpu6050_sample_t` menjadi `bb_storage_sample_t` (mengisi `offset_ms`, `sensor_id`, dan `gyro = 0` untuk ADXL345), serta memperbarui flag `imu_i2c_ok` / `imu_spi_ok`.
- **Core â†’ Storage:** Core mengirim paket `bb_event_record_t` (maks 2048 sampel) melalui FreeRTOS Queue ke writer task berprioritas lebih rendah (`stack >= 4096â€“6144 B`), lalu meneruskan `sd_ok` dan `event_count` ke Interface.
- **Storage â†’ Interface:** Saat diintegrasikan, Interface harus mengambil daftar file `.CSV` selesai lewat `bb_storage_list_completed_events()`, memvalidasi nama file dengan `bb_storage_is_completed_event_filename()`, membaca status via `bb_storage_get_status()`, dan melayani unduhan HTTP dengan mematuhi batasan `vfs_fat.c`.

---

## 9. Penilaian Awal Kompatibilitas Integrasi (*Read-Only Assessment*)

> Bagian ini adalah evaluasi teknis awal tanpa mengubah kode sumber modul mana pun.

| No | Aspek Evaluasi | Temuan Faktual Antar-Modul | Tingkat Risiko & Dampak Integrasi |
|---|---|---|---|
| 1 | **Versi ESP-IDF** | Storage diverifikasi penuh pada **ESP-IDF `v5.4.4`**. Driver IMU (`driver/i2c_master.h`, `driver/spi_master.h`) ditulis untuk **ESP-IDF `v5.4.4`** (tercatat di komentar header). Sebaliknya, `blackbox_interface/sdkconfig.esp32-s3-devkitc-1#L3` *(local-only, git-ignored)* ter-generate oleh **ESP-IDF `6.1.0`** via PlatformIO. | **TINGGI.** PlatformIO & `idf.py` wajib diselaraskan ke **satu versi ESP-IDF (direkomendasikan `v5.4.4`)** agar tidak muncul *breaking change* API Wi-Fi/HTTP/VFS/I2C/FATFS. |
| 2 | **Framework Arduino vs ESP-IDF** | Seluruh modul memakai **ESP-IDF** (`framework = espidf` pada `platformio.ini`, tidak ada kode Arduino `.ino`/`.cpp`). Namun struktur folder berbeda: Storage & IMU memakai proyek standar `idf.py` (`main/`), sedangkan Fakih memakai tata letak PlatformIO (`src/` + `platformio.ini`). | **SEDANG.** Saat penggabungan akhir, pilih satu sistem build utama (direkomendasikan proyek `idf.py` standar dengan seluruh komponen di `components/`). |
| 3 | **Bahasa C vs C++** | Seluruh modul memakai **bahasa C murni** (`.c`/`.h`) dengan guard `#ifdef __cplusplus extern "C"` di semua header publik. | **RENDAH (Kompatibel).** Tidak ada konflik *name mangling* atau runtime C++. |
| 4 | **Duplikasi `app_main()`** | Terdapat **3** `app_main()` terpisah: [`main/main.c`](./main/main.c), `blackbox_imu_sensors/main/main.c` *(local-only, git-ignored)*, dan `blackbox_interface/src/main.c` *(local-only, git-ignored)*. | **TINGGI (Pasti gagal link jika digabung mentah).** Proyek final hanya boleh punya **satu** `app_main()` milik `blackbox_core`. |
| 5 | **Penamaan Komponen & Duplikasi `blackbox_storage`** | `blackbox_imu_sensors/components/` memuat salinan **lama** `blackbox_storage` (identik commit `6f490bd`), sedangkan `components/blackbox_storage/` adalah versi **terbaru** yang sudah di-hardening (`f1e4084`). | **KRITIS.** Jika komponen dari folder Abraham disalin semua, versi baru berisiko tertimpa atau memicu komponen duplikat. **Wajib** ambil `blackbox_storage` hanya dari ``. |
| 6 | **Dependensi CMake** | - `blackbox_imu_i2c`: `REQUIRES esp_driver_i2c esp_driver_gpio esp_timer`<br>- `blackbox_imu_spi`: `REQUIRES esp_driver_spi esp_driver_gpio esp_timer`<br>- `blackbox_storage`: `REQUIRES esp_driver_sdspi esp_driver_spi esp_driver_gpio` + `PRIV_REQUIRES fatfs sdmmc vfs log freertos`<br>- `blackbox_interface`: `REQUIRES esp_wifi esp_netif esp_event esp_http_server esp_driver_gpio driver freertos` (mencampur `esp_driver_gpio` baru dan `driver` lama, serta belum me-require `blackbox_storage`).<br>- `blackbox_interface/src/CMakeLists.txt` memakai `FILE(GLOB_RECURSE ...)`. | **SEDANG.** Komponen `blackbox_interface` perlu membersihkan dependensi `driver` vs `esp_driver_*` sesuai ESP-IDF `v5.4.4` dan menambahkan `blackbox_storage` saat endpoint SD diimplementasikan. |
| 7 | **Alokasi Pin GPIO** | - `blackbox_imu_spi`: default `SPI3_HOST` (MOSI=11, MISO=13, SCLK=12, CS=10)<br>- `blackbox_imu_i2c`: default `I2C_NUM_0` (SDA=8, SCL=9)<br>- `blackbox_interface`: `BB_LED_GPIO = GPIO_NUM_2` (OLED I2C belum ditentukan)<br>- `blackbox_storage`: semua pin default `GPIO_NUM_NC` (`-1`). | **SEDANG.** Nilai default saat ini tidak saling bertabrakan secara angka, tetapi pin microSD & OLED belum ditetapkan dan **seluruh pin wajib diverifikasi** terhadap board ESP32-S3 fisik (hindari pin Flash/PSRAM/strapping/USB). |
| 8 | **Kepemilikan Bus `SPI2_HOST` / `SPI3_HOST`** | `blackbox_imu_spi` default memakai `SPI3_HOST` (`max_transfer_sz = 64`, **SPI Mode 3**); `blackbox_storage` default memakai `SPI2_HOST` (`SDSPI_DEFAULT_HOST`, **SPI Mode 0**, mensyaratkan `max_transfer_sz >= 4000` + `SPI_DMA_CH_AUTO`). Keduanya punya flag `manage_spi_bus`. | **SEDANGâ€“TINGGI.** **Rekomendasi kuat: pisahkan bus (`SPI2_HOST` untuk microSD, `SPI3_HOST` untuk ADXL345).** Jika tetap berbagi 1 bus, Core wajib memanggil `spi_bus_initialize()` dengan `max_transfer_sz >= 4000` (bukan memakai init 64-byte milik `blackbox_imu_spi`), menahan kedua CS HIGH, dan menerima risiko latensi `sdspi_host` `poll_busy()` terhadap sampling 100 Hz. |
| 9 | **Konfigurasi Bus I2C** | `blackbox_imu_i2c` memakai API **`driver/i2c_master.h`** (400 kHz, internal pull-up aktif, mendukung `manage_i2c_bus = false` + `existing_bus`). OLED fisik di `blackbox_interface` belum diimplementasikan. | **SEDANG.** Saat OLED SSD1306 ditambahkan di `I2C_NUM_0`, OLED **dilarang keras** memakai driver warisan `driver/i2c.h` (konflik runtime ESP-IDF v5); harus berbagi `i2c_master_bus_handle_t` yang sama melalui `existing_bus` dan memiliki proteksi konkurensi bus/akses. |
| 10 | **Satuan Sampel Sensor** | `blackbox_imu_spi` (`accel_*_mg`), `blackbox_imu_i2c` (`accel_*_mg`, `gyro_*_mdps`), dan `blackbox_storage` (`accel_*_mg`, `gyro_*_mdps`) **semuanya sudah seragam memakai `int32_t` fixed-point `mg` & `mdps`**. MPU6050 juga mengembalikan `int16_t temp_c_x100` (tidak ada kolom suhu di `CSV v1`). | **RENDAH (Selaras).** Hanya perlu konfirmasi `blackbox_core` bahwa kolom suhu diabaikan dan apakah kalibrasi offset diam diperlukan sebelum deteksi guncangan. |
| 11 | **Format Timestamp** | Driver IMU menghasilkan `int64_t timestamp_us` dari `esp_timer_get_time()`. `bb_storage_sample_t` memakai `uint64_t timestamp_us` + `int32_t offset_ms`. Stub CSV di `blackbox_interface` memakai kolom `timestamp_ms`. | **RENDAHâ€“SEDANG.** Core perlu mengonversi `int64_t` â†’ `uint64_t` secara aman dan menghitung `offset_ms` relatif terhadap trigger. Stub `/download` Fakih akan diganti oleh file `.CSV` asli Storage. |
| 12 | **Kepemilikan Task FreeRTOS, Tick, Stack & Partisi** | - `CONFIG_FREERTOS_HZ`: `1000` di Storage `sdkconfig.defaults` vs `100` di Interface `sdkconfig.esp32-s3-devkitc-1` (berpengaruh pada presisi `vTaskDelay` 10 ms untuk 100 Hz!).<br>- `CONFIG_FATFS_FS_LOCK`: `16` di Storage vs `0` di Interface.<br>- `CONFIG_ESP_MAIN_TASK_STACK_SIZE`: `6144` di Storage vs `3584` di Interface.<br>- **Ukuran Firmware & Partisi:** `blackbox_interface` sendiri menghasilkan `firmware.bin` **`813.136` B** (~794 KB) pada partisi `Single factory app` 1 MB (`1.048.576` B) â€” ruang sisa hanya ~235 KB sebelum ditambah Core, Storage, FATFS, dan driver sensor!<br>- `bb_interface_init()` memanggil `esp_event_loop_create_default()` tanpa cek `ESP_ERR_INVALID_STATE` dan menyetel `cfg.nvs_enable = false` (bila Core memakai NVS untuk menyimpan `event_id` terakhir antar-reboot, konflik NVS/Wi-Fi harus dicek).<br>- Driver IMU tidak punya mutex internal dan harness `main.c` memakai `vTaskDelay` (bukan `vTaskDelayUntil`). | **TINGGI.** Proyek gabungan **wajib** membawa `CONFIG_FREERTOS_HZ=1000`, `CONFIG_FATFS_FS_LOCK=16`, menaikkan/menyesuaikan **tabel partisi & Flash (>= 4 MB / partisi app >= 1.5â€“2 MB)** sesuai board fisik, dan memusatkan kepemilikan task & event loop di `blackbox_core`. |
| 13 | **Kompatibilitas API Storage** | `bb_storage_write_event()` menerima `bb_event_record_t` + array `bb_storage_sample_t` (sinkron/blocking); `bb_storage_get_status()` bersifat atomik/*lock-free*; `bb_interface_status_t` sudah memiliki field `sd_ok` dan `event_count` yang dapat diisi dari `bb_storage_get_status()` + `bb_storage_get_stats()` atau counter Core. | **RENDAHâ€“SEDANG.** Core hanya perlu lapisan adaptor ringan untuk menyusun `bb_event_record_t` dari pembacaan kedua IMU dan menyinkronkan `event_id` agar tidak duplikat (`ESP_ERR_INVALID_STATE`). |
| 14 | **Akses File HTTP & Sinkronisasi** | `download_get_handler()` di `blackbox_interface.c` masih stub statis; `root_get_handler()` memakai buffer stack `char html[512]` (terlalu kecil jika harus merender daftar file `.CSV`). Di ESP-IDF `v5.4.4`, `vfs_fat.c` memiliki risiko konkurensi jika `opendir()`/`stat()` dipanggil langsung saat writer aktif. | **TINGGI.** Saat dihubungkan ke Storage, `blackbox_interface` **wajib**: (1) mengambil daftar via `bb_storage_list_completed_events()`, (2) memvalidasi nama file dengan `bb_storage_is_completed_event_filename()`, (3) membuka file via `fopen(".../E*.CSV", "rb")` lalu memakai `fstat(fileno(fp), &st)` atau *chunked transfer* (dilarang `opendir()`/`stat()` langsung di `/sdcard`), (4) membatasi stream HTTP aktif `<= max_open_files - 1`, dan (5) memperbesar/menggunakan `httpd_resp_send_chunk()` untuk halaman HTML daftar file. |

---

## 10. Kontribusi yang Masih Tertunda (*Pending Contributions*)

1. **Komponen `blackbox_core` (Trialdy):**
   - Belum ada file diterima. Diharapkan menyediakan task sampling 100 Hz (`vTaskDelayUntil`), *rolling buffer* pre/post-event, logika pemicu/deteksi event, antrean + writer task Storage (`stack >= 4096â€“6144 B`), pengelolaan `event_id` antar-reboot, dan sinkronisasi status ke `blackbox_interface`.
2. **Klarifikasi & Kontribusi Dzikra:**
   - Belum ada file terpisah maupun konfirmasi tanggung jawab aktual di antara 5 modul sistem.
3. **Penyelesaian `blackbox_interface` (Fakih):**
   - Implementasi driver OLED fisik (SSD1306 via `driver/i2c_master.h`), daftar & unduhan file `.CSV` nyata dari `/sdcard` sesuai aturan `vfs_fat.c`, serta penyelarasan versi ESP-IDF ke `v5.4.4`.
4. **Pengujian Hardware Fisik (Seluruh Tim):**
   - Konfirmasi model board ESP32-S3 (Flash/PSRAM), penetapan peta pin GPIO final, perakitan wiring 3.3V, dan uji bring-up microSD + ADXL345 + MPU6050 + OLED/Wi-Fi.

---

## 11. Pertanyaan yang Harus Dikonfirmasi ke Anggota Tim

### Kepada Abraham & Dzikra
1. **Pembagian Kepemilikan Sensor:** Abraham mengirim kedua driver (`blackbox_imu_spi` untuk ADXL345 dan `blackbox_imu_i2c` untuk MPU6050). Apakah Abraham mengerjakan keduanya, atau salah satunya merupakan bagian Dzikra?
2. **Status Build & Hardware Sensor:** Apakah `blackbox_imu_spi` dan `blackbox_imu_i2c` sudah pernah dikompilasi dengan ESP-IDF `v5.4.4` dan diuji membaca chip ADXL345 & MPU6050 fisik?
3. **Validitas Pin Default:** Apakah pin `SPI3_HOST` (`MOSI=11, MISO=13, SCLK=12, CS=10`) dan `I2C_NUM_0` (`SDA=8, SCL=9`) sudah sesuai wiring board tim?

### Kepada Fakih (`blackbox_interface`)
4. **Versi ESP-IDF:** Mengapa `sdkconfig.esp32-s3-devkitc-1` ter-generate dengan **ESP-IDF 6.1.0** â€” apakah bersedia menurunkan/menyamakan target ke **ESP-IDF `v5.4.4`** agar seragam dengan Storage dan IMU?
5. **Implementasi OLED & Endpoint HTTP SD:** Pin/alamat OLED SSD1306 apa yang direncanakan (`0x3C` pada `I2C_NUM_0` bersama MPU6050?), dan apakah endpoint `/download?file=E0000001.CSV` sudah siap mengikuti kontrak `bb_storage_list_completed_events()` + `bb_storage_is_completed_event_filename()` + `httpd_resp_send_chunk()`?

### Kepada Trialdy (`blackbox_core`)
6. **Kesiapan `blackbox_core`:** Kapan repositori/komponen `blackbox_core` tersedia, dan apakah kontrak `bb_event_record_t` (`mg`/`mdps`, maks 2048 sampel, `event_id` unik) di [`02-KONTRAK-INTEGRASI.md`](./docs/architecture/data-contracts.md) sudah disetujui?
7. **Kepemilikan `app_main()` & Bus:** Apakah `blackbox_core` akan menjadi pemilik proyek gabungan utama (`main/main.c`), bus SPI/I2C bersama (jika dibagi), dan persistensi `event_id`?

### Kepada Seluruh Tim & Ketua Kelompok
8. **Spesifikasi Board & Pinout Final:** Varian ESP32-S3 apa yang dipakai (ukuran Flash 4/8/16 MB, PSRAM, tabel partisi untuk Wi-Fi + HTTP > 1 MB), dan bagaimana peta GPIO final untuk microSD, ADXL345, MPU6050, OLED, dan LED?
9. **Topologi SPI:** Sepakat memakai **2 bus SPI terpisah** (`SPI2_HOST` microSD + `SPI3_HOST` ADXL345) agar sampling 100 Hz tidak terhambat tulis SD?

---

## 12. Rekomendasi Langkah Selanjutnya

1. **Konfirmasi Tim (Chat / Rapat Singkat):** Kunci pembagian tugas aktual **Abraham vs Dzikra**, versi standar **ESP-IDF `v5.4.4`**, spesifikasi board ESP32-S3, peta pin GPIO final, dan keputusan bus SPI terpisah (`SPI2_HOST` + `SPI3_HOST`).
2. **Jangan Gabung Kode Secara Terburu-buru:** Pertahankan [``](./README.md) tetap bersih dan terverifikasi; jangan memakai salinan lama `blackbox_storage` yang berada di dalam `blackbox_imu_sensors/components/blackbox_storage/`.
3. **Verifikasi Build Terisolasi Sensor IMU:** Pada tahap berikutnya (di proyek/branch terpisah), uji kompilasi `blackbox_imu_spi` dan `blackbox_imu_i2c` menggunakan **ESP-IDF `v5.4.4`** dan verifikasi di board fisik ESP32-S3 + sensor nyata.
4. **Terima & Tinjau `blackbox_core` (Trialdy):** Setelah `blackbox_core` tersedia, buat satu proyek/repositori integrasi ESP-IDF `v5.4.4` baru yang menarik `components/blackbox_storage/` (dari Aditya), `components/blackbox_imu_spi/` & `components/blackbox_imu_i2c/` (dari Abraham/Dzikra), `components/blackbox_interface/` (dari Fakih setelah diselaraskan ke v5.4.4), dan `sdkconfig.defaults` dengan tabel partisi app yang memadai (`> 1 MB`).
5. **Uji Hardware Bertahap:** Ikuti prosedur uji fisik pada [`docs/07-HARDWARE-BRINGUP-CHECKLIST.md`](./docs/hardware/hardware-bringup.md) sebelum melakukan uji *end-to-end* penuh (Sensor â†’ Core â†’ Storage â†’ microSD â†’ Web HTTP).
