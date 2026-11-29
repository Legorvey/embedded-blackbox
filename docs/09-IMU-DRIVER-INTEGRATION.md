# 09 — Audit Teknis & Verifikasi Terisolasi Driver Dual-IMU (`blackbox_imu_spi` & `blackbox_imu_i2c`)

> **Status Phase 8: `PARTIAL` (Audit Teknis & Verifikasi Build Terisolasi Lulus; Impor ke Repositori Publik Tertunda).**  
> Seluruh audit register, API, kompatibilitas `blackbox_storage`, kompilasi penuh **ESP-IDF `v5.4.4` (`esp32s3`)**, dan uji logika host *mocked* telah selesai **di luar repositori publik ini**. Kode sumber kedua driver sensor **belum** dimasukkan atau di-*commit* ke `components/` karena persetujuan publikasi publik dan konfirmasi atribusi penulis (Abraham vs Dzikra) belum diselesaikan.

---

## 1. Provenance Sumber & Gerbang Otorisasi Kontributor

- **Asal Paket Eksternal:** Diterima melalui chat grup tim oleh **Abraham** (disimpan utuh di direktori staging workspace lokal `blackbox_imu_sensors/`).
- **Isi Paket Eksternal:**
  - `blackbox_imu_spi/` — Driver akselerometer 3-sumbu **ADXL345** via **SPI**.
  - `blackbox_imu_i2c/` — Driver IMU 6-DOF **MPU6050** via **I2C**.
  - `blackbox_storage/` — Salinan usang komponen Storage milik Aditya (identik byte-per-byte dengan commit awal `6f490bd` sebelum hardening `b3db0ff`–`f1e4084`; **dilarang diimpor**).
  - `main/` — Harness polling dual-IMU 100 Hz mandiri (`TEST_IMU`, tidak diimpor ke `main/` repositori).
- **Status Otorisasi & Atribusi (Alasan Penundaan Impor):**
  1. Kedua file driver (`blackbox_imu_spi.c/.h`, `blackbox_imu_i2c.c/.h`) **belum memuat header hak cipta maupun `SPDX-License-Identifier`**.
  2. Pembagian kepenulisan personal antara **Abraham** dan **Dzikra** belum terkonfirmasi.
  3. Pengiriman berkas ke chat grup kuliah **tidak otomatis** berarti izin publikasi ke repositori GitHub publik (`https://github.com/Legorvey/embedded-blackbox.git`).
  4. Oleh karena itu, pada Phase 8 kode kontributor **tidak** disalin/di-commit ke repositori ini, melainkan diaudit dan diverifikasi pada proyek scratch lokal terisolasi.

---

## 2. Audit Teknis `blackbox_imu_spi` (ADXL345 SPI)

- **Antarmuka & Konfigurasi Default:** `SPI3_HOST`, `MOSI = GPIO_NUM_11`, `MISO = GPIO_NUM_13`, `SCLK = GPIO_NUM_12`, `CS = GPIO_NUM_10`, clock `2 MHz`, `manage_spi_bus = true` *(seluruh pin default berstatus `UNVERIFIED ON HARDWARE`)*.
- **Konfigurasi Register & Framing SPI (Terverifikasi Sesuai Datasheet ADXL345):**
  - SPI **Mode 3** (`CPOL = 1, CPHA = 1`, `dev_cfg.mode = 3`), 4-wire SPI.
  - Framing perintah: read bit `0x80`, multi-byte bit `0x40`, alamat register topeng 6-bit (`reg & 0x3F`).
  - `DEVID (0x00)`: verifikasi wajib `0xE5` saat `bb_adxl345_init()`.
  - `DATA_FORMAT (0x31) = 0x0B`: `FULL_RES = 1` (`256 LSB/g` = `3.90625 mg/LSB`) pada rentang `±16g`.
  - `BW_RATE (0x2C) = 0x0A`: Output Data Rate **100 Hz**.
  - `POWER_CTL (0x2D) = 0x08`: mode pengukuran aktif (`0x00` standby saat `bb_adxl345_deinit()`).
  - `DATAX0 (0x32)`: burst read 6 byte (*Little-Endian*: LSB lalu MSB per sumbu `X, Y, Z`).
- **API Publik & Struktur Data:**
  - Fungsi: `bb_adxl345_init()`, `bb_adxl345_deinit()`, `bb_adxl345_read_sample()`, `bb_adxl345_self_test()`.
  - Output `bb_adxl345_sample_t`: `int64_t timestamp_us` (`esp_timer_get_time()`), `int32_t accel_x_mg`, `int32_t accel_y_mg`, `int32_t accel_z_mg`.
  - Konversi `mg`: `((int64_t)raw * 1000) / 256` — aman dari *integer overflow* hingga rentang penuh `±16g`.
- **Klasifikasi `bb_adxl345_self_test()`:**
  - Hanya melakukan pemeriksaan komunikasi/identitas (`DEVID == 0xE5`) dan 1 kali pembacaan sampel; **bukan** *electrostatic self-test* bawaan chip ADXL345 (`DATA_FORMAT` bit 7 `SELF_TEST`).
- **Temuan Cacat / Kelemahan untuk Hardening Setelah Izin Impor:**
  1. Tidak memvalidasi batas atas `cfg->clock_speed_hz` (maksimum datasheet ADXL345 adalah **5 MHz**; nilai `20 MHz` saat ini diterima tanpa error).
  2. Tidak memeriksa duplikasi atau tabrakan pin `mosi`/`miso`/`sclk`/`cs` saat `manage_spi_bus = true`.
  3. Saat `manage_spi_bus = true`, menyetel `bus_cfg.max_transfer_sz = 64` byte — **tidak kompatibel** jika bus yang sama hendak dibagi dengan `blackbox_storage` (ESP-IDF `v5.4.4` `spi_master.c` menolak transaksi melebihi `max_transfer_sz * 8` dengan `ESP_ERR_INVALID_ARG`, sedangkan SDSPI butuh `>= 4000` byte).
  4. Menggunakan buffer stack tidak ter-align (`uint8_t tx_buf[17], rx_buf[17]`) bersama `SPI_DMA_CH_AUTO`, yang memicu alokasi *bounce buffer* internal oleh `spi_master.c` pada setiap pembacaan 100 Hz.
  5. `CMakeLists.txt` belum mendeklarasikan `PRIV_REQUIRES log` secara eksplisit (bergantung dependensi transitif).
  6. `bb_adxl345_deinit()` mengabaikan nilai balik `spi_bus_remove_device()` / `spi_bus_free()`; driver tidak memiliki mutex internal (asumsi akses dari 1 task saja).

---

## 3. Audit Teknis `blackbox_imu_i2c` (MPU6050 I2C)

- **Antarmuka & Konfigurasi Default:** `I2C_NUM_0`, `SDA = GPIO_NUM_8`, `SCL = GPIO_NUM_9`, alamat `0x68` (mendukung `0x68`/`0x69`), `400 kHz`, `accel_range = ±8g`, `gyro_range = ±500 dps`, `manage_i2c_bus = true`, `existing_bus = NULL` *(pin default berstatus `UNVERIFIED ON HARDWARE`)*.
- **Konfigurasi Register & Driver ESP-IDF `v5.4.4` (`driver/i2c_master.h`):**
  - Menggunakan API I2C Master modern (`i2c_new_master_bus`, `i2c_master_bus_add_device`, `i2c_master_transmit`, `i2c_master_transmit_receive`, `i2c_master_bus_rm_device`, `i2c_del_master_bus`) yang pada `i2c_master.c` sudah memproteksi transaksi per-bus dengan `bus_lock_mux`.
  - `WHO_AM_I (0x75)`: mencatat warning jika `!= 0x68`, tetap lanjut init (untuk toleransi modul kompatibel).
  - `PWR_MGMT_1 (0x6B) = 0x01`: bangun dari sleep + clock PLL X-gyro (`0x40` sleep saat `deinit`).
  - `CONFIG (0x1A) = 0x03`: DLPF ~44 Hz (rate dasar internal 1 kHz).
  - `SMPLRT_DIV (0x19) = 9`: Sample Rate = `1000 / (1 + 9) = 100 Hz`.
  - `GYRO_CONFIG (0x1B)` & `ACCEL_CONFIG (0x1C)`: mengonfigurasi bit `FS_SEL` / `AFS_SEL` sesuai rentang (`0..3`).
  - `ACCEL_XOUT_H (0x3B)`: burst read 14 byte (*Big-Endian*: MSB lalu LSB) mencakup `ACCEL(6) + TEMP(2) + GYRO(6)`.
- **API Publik & Struktur Data:**
  - Fungsi: `bb_mpu6050_init()`, `bb_mpu6050_deinit()`, `bb_mpu6050_read_sample()`, `bb_mpu6050_self_test()`.
  - Output `bb_mpu6050_sample_t`: `int64_t timestamp_us`, `int32_t accel_{x,y,z}_mg`, `int32_t gyro_{x,y,z}_mdps`, `int16_t temp_c_x100`.
  - Konversi skala memakai `int64_t` (`accel` dibagi `16384/8192/4096/2048`, `gyro` dikali `10000` lalu dibagi `1310/655/328/164`) dan suhu `((int32_t)raw_temp * 100) / 340 + 3653` (`-5984..+13290`, muat di `int16_t`).
- **Klasifikasi `bb_mpu6050_self_test()`:**
  - Hanya membaca `WHO_AM_I` (bahkan tanpa memvalidasi nilainya!) dan melakukan 1 kali pembacaan sampel; **bukan** *factory-trim electrostatic self-test* MPU6050 (`SELF_TEST_X..A`).
- **Temuan Cacat / Kelemahan untuk Hardening Setelah Izin Impor:**
  1. **Bug ketidaksesuaian enum skala (*silent 4x/2x scaling corruption*):** `bb_mpu6050_init()` tidak memvalidasi `accel_range` (`0..3`) maupun `gyro_range` (`0..3`). Nilai tidak valid seperti `4` dimasking `(4 & 0x03) << 3 = 0` sehingga hardware disetel ke `±2g`, sedangkan `accel_range_to_lsb()` fallback ke default `4096` (`±8g`) — menghasilkan pembacaan percepatan meleset **4× lipat** *(terverifikasi direproduksi pada uji host)*.
  2. **Tidak ada jeda stabilisasi bangun (*wake-up settling delay*):** setelah menulis `PWR_MGMT_1 = 0x01`, spesifikasi MPU6050 mensyaratkan waktu stabilisasi PLL/gyro hingga ~30 ms sebelum pembacaan sampel pertama.
  3. **Validasi konfigurasi kurang lengkap:** belum memvalidasi `i2c_port` (`I2C_NUM_0`/`1`), belum menolak `sda_io_num == scl_io_num`, dan belum membatasi `scl_speed_hz <= 400000` (batas Fast-Mode MPU6050).
  4. **`bb_mpu6050_self_test()` terlalu lemah:** menerima `WHO_AM_I = 0x00` atau `0xFF` selama transaksi I2C mendapat ACK *(terverifikasi direproduksi pada uji host)*.
  5. `CMakeLists.txt` belum mendeklarasikan `PRIV_REQUIRES log` secara eksplisit; `bb_mpu6050_deinit()` mengabaikan error code cleanup; tidak ada mutex internal untuk `init`/`deinit`.

---

## 4. Kompatibilitas dengan `blackbox_storage` & Pemetaan ke `blackbox_core`

Perbandingan langsung terhadap [`components/blackbox_storage/include/blackbox_storage.h`](../components/blackbox_storage/include/blackbox_storage.h) memastikan struktur data kedua sensor sudah selaras dengan kontrak CSV `v1`:

| Field di `bb_storage_sample_t` | Sumber dari `bb_adxl345_sample_t` (`blackbox_imu_spi`) | Sumber dari `bb_mpu6050_sample_t` (`blackbox_imu_i2c`) | Catatan Integrasi `blackbox_core` |
|---|---|---|---|
| `uint64_t timestamp_us` | `(adxl.timestamp_us >= 0) ? (uint64_t)adxl.timestamp_us : 0ULL` | `(mpu.timestamp_us >= 0) ? (uint64_t)mpu.timestamp_us : 0ULL` | Keduanya memanggil `esp_timer_get_time()` (`int64_t`); konversi dengan penjagaan non-negatif. |
| `int32_t offset_ms` | Dihitung Core relatif terhadap `trigger_timestamp_us` | Dihitung Core relatif terhadap `trigger_timestamp_us` | `< 0` pre-event, `0` trigger, `> 0` post-event. |
| `uint8_t sensor_id` | `BB_SENSOR_ADXL345_SPI` (`2`) | `BB_SENSOR_MPU6050_I2C` (`1`) | Sudah terdefinisi di `bb_sensor_id_t`. |
| `int32_t accel_{x,y,z}_mg` | `adxl.accel_{x,y,z}_mg` | `mpu.accel_{x,y,z}_mg` | Satuan sama persis (`int32_t` milli-g, `1000 mg = 1g`). |
| `int32_t gyro_{x,y,z}_mdps` | **`0, 0, 0`** | `mpu.gyro_{x,y,z}_mdps` | ADXL345 adalah akselerometer 3-axis murni; sesuai kontrak `0` untuk sensor tanpa gyro. |
| *(Tidak tersimpan di CSV v1)* | — | `mpu.temp_c_x100` | Suhu internal MPU6050 tidak memiliki kolom di `bb_storage_sample_t` (diabaikan oleh Storage). |

- **Batas Kapasitas:** Satu `bb_event_record_t` menampung maks `BB_STORAGE_MAX_SAMPLES = 2048` sampel (`~10 detik @ 100 Hz × 2 sensor`).
- **Kepemilikan Memori:** Core memiliki buffer `samples[]` dan boleh menggunakannya kembali setelah `bb_storage_write_event()` kembali.

---

## 5. Arsitektur Bus SPI & I2C yang Diusulkan *(Belum Final Hardware)*

| Bus Periferal ESP32-S3 | Perangkat Usulan | Mode & Konfigurasi | Catatan Teknis Terverifikasi |
|---|---|---|---|
| **`SPI2_HOST`** | `blackbox_storage` (microSD) | **SPI Mode 0**, `manage_spi_bus = true` | Mendukung DMA penuh (`max_transfer_sz >= 4000`) terpisah dari jitter pembacaan IMU. |
| **`SPI3_HOST`** | `blackbox_imu_spi` (ADXL345) | **SPI Mode 3**, `2 MHz`, `manage_spi_bus = true` | Memisahkan ADXL345 ke `SPI3_HOST` menghindari konflik `max_transfer_sz = 64` dan pemblokiran lock bus oleh `sdspi_host` `poll_busy()`. |
| **`I2C_NUM_0`** | `blackbox_imu_i2c` (MPU6050) + rencana OLED (`blackbox_interface`) | `driver/i2c_master.h`, `400 kHz`, `0x68` (+ OLED `0x3C`) | Pemilik bus I2C utama (Core/Board init) memanggil `i2c_new_master_bus()`, lalu meneruskan handle ke `mpu_cfg.existing_bus` (`manage_i2c_bus = false`). OLED **dilarang** memakai `driver/i2c.h` lama. |

> **Peringatan Pin GPIO:** Pin default pada driver (`SPI3_HOST`: `10/11/12/13`; `I2C_NUM_0`: `8/9`) belum divalidasi terhadap papan ESP32-S3 fisik tim. Tidak ada pin GPIO baru yang ditetapkan pada Phase 8.

---

## 6. Hasil Verifikasi Build & Pengujian Terisolasi (29 November 2026)

> **Catatan Kejujuran:** Seluruh verifikasi di bawah dijalankan pada **salinan terisolasi di direktori scratch di luar repositori ini**, dengan **kode driver asli yang tidak dimodifikasi**. Pengujian **perangkat keras fisik** masih **`UNVERIFIED ON HARDWARE`**.

### A. Verifikasi Build & Linking ESP-IDF `v5.4.4` (`esp32s3`) Terisolasi (`phase8_imu_verify`)

- **Komponen yang terhubung:** Salinan unmodified `blackbox_imu_spi` + `blackbox_imu_i2c` bersama [`components/blackbox_storage/`](../components/blackbox_storage/README.md) kanonis (via `EXTRA_COMPONENT_DIRS`) dan `main.c` harness yang memanggil seluruh API publik di balik penjaga `s_enable_hardware_exec = 0`.
- **Toolchain:** ESP-IDF `v5.4.4`, CMake `3.30.2`, Ninja `1.12.1`, `xtensa-esp32s3-elf-gcc` `14.2.0`.
- **Hasil Build (`idf.py build`, target `esp32s3`):** **EXIT CODE `0`** (`0` errors, `0` warnings pada `blackbox_imu_*`):
  - `phase8_imu_verify.bin`: `248,304` byte (`0x3c9f0`, `76%` bebas dari partisi app `1 MB`)
  - `phase8_imu_verify.elf`: `4,399,620` byte
  - `libblackbox_imu_spi.a`: `36,322` byte
  - `libblackbox_imu_i2c.a`: `41,410` byte
  - `libblackbox_storage.a`: `189,128` byte
- **Verifikasi Simbol ELF (`xtensa-esp32s3-elf-nm -C phase8_imu_verify.elf`):** Seluruh simbol publik dipertahankan linker pada segmen kode `.text` (`T`):
  - `bb_adxl345_init`, `bb_adxl345_deinit`, `bb_adxl345_read_sample`, `bb_adxl345_self_test`
  - `bb_mpu6050_init`, `bb_mpu6050_deinit`, `bb_mpu6050_read_sample`, `bb_mpu6050_self_test`
  - `bb_storage_validate_event`

### B. Pengujian Host *Mocked* C11 (`MinGW GCC 4.9.2`, `-std=c11 -Wall -Wextra -Werror`)

- **Sifat Pengujian:** **SIMULATED / MOCKED** — mengompilasi langsung file asli `blackbox_imu_spi.c` dan `blackbox_imu_i2c.c` terhadap mock SPI/I2C/GPIO/timer (bukan komunikasi elektrik fisik).
- **Hasil:** Kompilasi `0` warnings (`exit code: 0`), eksekusi **`5/5 passed, 0 failed`** (`exit code: 0`):
  1. `test_adxl345_lifecycle_and_registers` — validasi `NULL`/pre-init/invalid host & CS, rollback `DEVID != 0xE5`, register init (`0x31=0x0B`, `0x2C=0x0A`, `0x2D=0x08`), `manage_spi_bus=false`, `deinit` standby `0x00`.
  2. `test_adxl345_datasheet_vectors_and_audit_findings` — verifikasi decoding Little-Endian Full-Res (`±1g`, `+15996 mg`, `-16000 mg`, `0`, `1 LSB = 3 mg` trunc), framing SPI `0xF2`, serta reproduksi tidak ditolaknya `clock_speed_hz = 20 MHz`.
  3. `test_mpu6050_lifecycle_and_ranges` — alamat valid/invalid, `manage_i2c_bus=false` dengan `NULL` vs `existing_bus`, register init (`0x6B=0x01`, `0x1A=0x03`, `0x19=9`, `0x1B`, `0x1C`), dan `deinit` sleep `0x40`.
  4. `test_mpu6050_datasheet_vectors_and_audit_findings` — vektor burst Big-Endian 14-byte di ke-4 skala accel (`±2g..±16g`) dan gyro (`±250..±2000 dps`), vektor suhu datasheet (`raw = 0/-3400/3400/-32768 -> 3653/2653/4653/-5984`), serta reproduksi **bug enum `accel_range=4` (skala meleset 4×)** dan `self_test` yang menerima `WHO_AM_I=0x00`.
  5. `test_storage_contract_conversion` — validasi pemetaan ke `bb_storage_sample_t` (`BB_SENSOR_ADXL345_SPI` + `gyro=0`, `BB_SENSOR_MPU6050_I2C`).

### C. Verifikasi Regresi Repositori Storage (`embedded-blackbox-storage-starter/`)

- `idf.py build` (`ESP-IDF v5.4.4`, `esp32s3`): **PASS (`exit code: 0`)** — `embedded_blackbox.bin` `205,056` byte (`0x32100`).
- `.\tests\run_tests.ps1`: **PASS (`exit code: 0`)** — cross-compile ESP32-S3 (`0 warnings`) dan **`8/8 passed, 0 failed`** pada MinGW GCC `4.9.2` serta MATLAB `lcc64`.

---

## 7. Syarat Membuka Gerbang Menuju Penyelesaian Penuh Phase 8

Sebelum `blackbox_imu_spi` dan `blackbox_imu_i2c` boleh diimpor, di-hardening, dan di-commit ke `components/` repositori publik ini:
1. Konfirmasi tertulis dari **Abraham** dan **Dzikra** mengenai pembagian atribusi penulis masing-masing modul.
2. Persetujuan eksplisit dari pemilik modul untuk memublikasikan kode mereka pada repositori GitHub publik (`Legorvey/embedded-blackbox`) beserta lisensinya (`SPDX-License-Identifier: MIT` atau kesepakatan tim).
3. Setelah izin diperoleh: impor hanya `blackbox_imu_spi/` dan `blackbox_imu_i2c/` (bukan `blackbox_storage/` lama dan bukan `main/` harness), terapkan perbaikan hardening di atas (validasi enum skala MPU6050, wake-up delay 30 ms, batas clock SPI `<= 5 MHz` & I2C `<= 400 kHz`, pin validation, explicit `PRIV_REQUIRES log`, perbaikan `self_test`), lalu jalankan pengujian ulang.
