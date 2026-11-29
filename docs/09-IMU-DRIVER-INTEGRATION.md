# 09 — Hardening & Verifikasi Terisolasi Driver Dual-IMU (`blackbox_imu_spi` & `blackbox_imu_i2c`)

> **Status Phase 8B: Teknis Hardening & Verifikasi `PASS` di Workbench Persisten; Impor ke Repositori Publik Tetap `PENDING` Otorisasi Kontributor.**  
> Seluruh perbaikan cacat driver, suite uji regresi host *mocked* (`9/9 PASS`), dan kompilasi/linking penuh **ESP-IDF `v5.4.4` (`esp32s3`)** telah diselesaikan di workbench persisten luar repositori: `imu_integration_workbench/` *(workspace lokal eksternal, tidak termasuk dalam arsip ZIP)*. Kode sumber driver kontributor **tidak** diimpor atau di-*commit* ke repositori Git publik ini karena izin publikasi publik dan pembagian atribusi penulis (**Abraham** vs **Dzikra**) masih belum dikonfirmasi secara tertulis.

---

## 1. Provenance Sumber & Gerbang Otorisasi Kontributor

- **Sumber Asli (Tidak Diubah):** `blackbox_imu_sensors/` *(workspace lokal eksternal, tidak termasuk dalam arsip ZIP)*, diterima melalui chat grup tim dari **Abraham** (13 file, seluruh SHA-256 diverifikasi tetap utuh tanpa modifikasi).
- **Salinan Hardening Persisten:** `imu_integration_workbench/components/` *(workspace lokal eksternal, tidak termasuk dalam arsip ZIP)*, berisi `blackbox_imu_spi` (ADXL345 SPI) dan `blackbox_imu_i2c` (MPU6050 I2C).
- **Pengecualian Keras:** `blackbox_imu_sensors/components/blackbox_storage/` (salinan usang commit `6f490bd`) dan `blackbox_imu_sensors/main/` (`TEST_IMU`) **tidak** disalin ke workbench maupun ke repositori.
- **Alasan Impor ke Repositori Masih Tertunda:**
  1. Belum ada persetujuan eksplisit dari pemilik modul untuk memublikasikan kode ke repositori GitHub publik (`https://github.com/Legorvey/embedded-blackbox.git`).
  2. Pembagian kepenulisan personal antara **Abraham** dan **Dzikra** belum dikonfirmasi secara resmi (tidak boleh mengklaim Abraham menulis kedua driver sendirian maupun melabelinya MIT secara sepihak).

---

## 2. Hardening `blackbox_imu_spi` (ADXL345 SPI) — Sebelum vs Sesudah

| Aspek | Sebelum (Sumber Asli) | Sesudah (Workbench Phase 8B) | Alasan Teknis |
|---|---|---|---|
| **Validasi Clock SPI** | `clock_speed_hz > 0` tanpa batas atas (menerima `20 MHz`). | Dibatasi `100000..5000000 Hz` (`BB_ADXL345_SPI_MIN_CLOCK_HZ`..`MAX_CLOCK_HZ`), ditolak dengan `ESP_ERR_INVALID_ARG` di luar rentang. | Datasheet ADXL345 Rev. G menetapkan clock SPI maksimum **5 MHz**. |
| **Validasi Pin & Konflik** | Tidak memeriksa duplikasi pin `{mosi, miso, sclk, cs}`. | Memvalidasi `GPIO_IS_VALID_*` ESP32-S3 dan menolak seluruh 6 pasangan duplikat saat `manage_spi_bus = true`; tetap menjaga mode eksternal bila `false`. | Mencegah tabrakan matriks GPIO sebelum `spi_bus_initialize()`. |
| **Buffer Transaksi & DMA** | `uint8_t tx_buf[17], rx_buf[17]` di stack (tidak 4-byte aligned). | Buffer statis `static DMA_ATTR uint8_t s_spi_tx_buf[20], s_spi_rx_buf[20]` (`max_transfer_sz = 64` tetap dipertahankan). | Menghindari alokasi *bounce buffer* per sampel (`heap_caps_aligned_alloc`) di `spi_master.c` ESP-IDF `v5.4.4`. |
| **Validasi `adxl345_read_regs()`** | Tidak memeriksa `rx_data == NULL`. | Menolak `rx_data == NULL \|\| len == 0 \|\| len > 16` dengan `ESP_ERR_INVALID_ARG`. | Mencegah *null-pointer dereference*. |
| **Rollback & Cleanup `deinit()`** | `bb_adxl345_deinit()` mengabaikan return value `spi_bus_remove_device()` & `spi_bus_free()`. | Helper `adxl345_rollback_init()` terpusat pada `init`; `deinit()` selalu mereset `s_initialized = false` dan mengembalikan error cleanup (`rm_err` / `free_err`). | Mencegah kebocoran handle dan *stale state* setelah kegagalan parsial. |
| **Timestamp & Self-Test** | Tidak memeriksa `esp_timer_get_time() < 0`; `self_test()` mengembalikan `ESP_FAIL` generik. | Menolak `now_us < 0` (`ESP_ERR_INVALID_STATE`); `self_test()` memisahkan error transport vs `DEVID != 0xE5` (`ESP_ERR_INVALID_RESPONSE`) dan didokumentasikan hanya sebagai cek komunikasi/identitas (bukan *electrostatic self-test*). | Menjamin integritas timestamp menuju Storage dan akurasi diagnostik. |
| **Dependensi CMake** | Hanya `REQUIRES esp_driver_spi esp_driver_gpio esp_timer`. | Menambahkan `PRIV_REQUIRES log esp_common` secara eksplisit. | Menghilangkan ketergantungan transitif tersembunyi di ESP-IDF `v5.4.4`. |

---

## 3. Hardening `blackbox_imu_i2c` (MPU6050 I2C) — Sebelum vs Sesudah

| Aspek | Sebelum (Sumber Asli) | Sesudah (Workbench Phase 8B) | Alasan Teknis |
|---|---|---|---|
| **Validasi Rentang Skala** | Tidak memvalidasi `accel_range`/`gyro_range` (`0..3`); nilai `4` dimasking `(4 & 0x03) << 3 = 0` (`±2g`) namun lookup fallback ke `4096` (`±8g`) → **error skala 4×**. | Memvalidasi `is_valid_accel_range()` & `is_valid_gyro_range()` sebelum menyentuh bus I2C; menolak nilai di luar enum dengan `ESP_ERR_INVALID_ARG`. | Memastikan konfigurasi register `ACCEL_CONFIG`/`GYRO_CONFIG` selalu konsisten dengan pembagi skala perangkat lunak. |
| **Urutan Bangun & Stabilisasi** | Langsung menulis `CONFIG`/`SMPLRT_DIV` dan membaca sampel tanpa jeda setelah `PWR_MGMT_1 = 0x01`. | Menambahkan `mpu6050_delay_ms(35)` (`BB_MPU6050_WAKEUP_DELAY_MS >= 30 ms`) setelah `PWR_MGMT_1 = 0x01` dan `mpu6050_delay_ms(10)` (`BB_MPU6050_SETTLE_DELAY_MS`) setelah konfigurasi ODR 100 Hz. | Memenuhi waktu start-up PLL/osillator datasheet MPU6050 dan memastikan sampel pertama valid. |
| **Validasi Port, Pin & Clock I2C** | Tidak memvalidasi `i2c_port`, `sda == scl`, atau batas atas `scl_speed_hz`. | Memvalidasi `I2C_NUM_0`/`I2C_NUM_1`, `GPIO_IS_VALID_OUTPUT_GPIO`, `sda != scl` saat `manage_i2c_bus = true`, `existing_bus != NULL` saat `false`, dan clock `10000..400000 Hz`. | Mematuhi batas Fast-Mode I2C MPU6050 (`400 kHz`) dan mencegah konflik GPIO. |
| **Validasi `WHO_AM_I` & Self-Test** | `init()` hanya mencetak `ESP_LOGW` bila `WHO_AM_I != 0x68`; `self_test()` tidak memeriksa nilai `WHO_AM_I` sama sekali. | `init()` menolak `WHO_AM_I != 0x68` dengan `ESP_ERR_NOT_FOUND` + rollback; `self_test()` menolak `WHO_AM_I != 0x68` dengan `ESP_ERR_INVALID_RESPONSE`. Tetap dibedakan dari *factory-trim electrostatic self-test*. | Mencegah sensor palsu/rusak lolos inisialisasi atau self-test. |
| **Rollback, `deinit()` & Timestamp** | `deinit()` mengabaikan return value `rm_device`/`del_master_bus`; tidak memeriksa `now_us < 0`. | Helper `mpu6050_rollback_init()`; `deinit()` selalu mereset state & skala default lalu mempropagasi error cleanup; `read_sample()` menolak `now_us < 0` (`ESP_ERR_INVALID_STATE`) dan tidak mengubah `*out_sample` saat error I2C. | Menghindari kebocoran resource dan data parsial korup saat `ESP_ERR_TIMEOUT`. |
| **Dependensi CMake** | Hanya `REQUIRES esp_driver_i2c esp_driver_gpio esp_timer`. | Menambahkan `PRIV_REQUIRES freertos log` secara eksplisit. | Diperlukan untuk `vTaskDelay`/`pdMS_TO_TICKS` dan `ESP_LOG*`. |

---

## 4. Kompatibilitas `blackbox_storage` & Pemetaan ke `blackbox_core`

Pemetaan terverifikasi terhadap [`components/blackbox_storage/include/blackbox_storage.h`](../components/blackbox_storage/include/blackbox_storage.h):

| Field `bb_storage_sample_t` | Sumber dari `bb_adxl345_sample_t` | Sumber dari `bb_mpu6050_sample_t` | Aturan Integrasi `blackbox_core` |
|---|---|---|---|
| `uint64_t timestamp_us` | `(uint64_t)adxl.timestamp_us` *(wajib `>= 0`)* | `(uint64_t)mpu.timestamp_us` *(wajib `>= 0`)* | Nilai `< 0` wajib ditolak (`ESP_ERR_INVALID_ARG`), tidak boleh difabrikasi menjadi `0`. |
| `int32_t offset_ms` | `(int32_t)((ts_us - trigger_us) / 1000)` | `(int32_t)((ts_us - trigger_us) / 1000)` | `< 0` pre-event, `0` trigger, `> 0` post-event. |
| `uint8_t sensor_id` | `BB_SENSOR_ADXL345_SPI` (`2`) | `BB_SENSOR_MPU6050_I2C` (`1`) | Sesuai enum `bb_sensor_id_t`. |
| `int32_t accel_{x,y,z}_mg` | `adxl.accel_{x,y,z}_mg` | `mpu.accel_{x,y,z}_mg` | Satuan seragam `int32_t` milli-g (`1000 mg = 1 g`). |
| `int32_t gyro_{x,y,z}_mdps` | `0, 0, 0` | `mpu.gyro_{x,y,z}_mdps` | ADXL345 hanya 3-axis accelerometer (`mdps` diisi `0`). |
| *(Diabaikan Storage)* | — | `mpu.temp_c_x100` | Tidak ada kolom suhu di `CSV v1`. |

- **Kontrak Bus SPI/I2C:** Direkomendasikan `SPI2_HOST` untuk `blackbox_storage` dan `SPI3_HOST` untuk `blackbox_imu_spi` (`manage_spi_bus = true`). Jika berbagi satu bus SPI (`manage_spi_bus = false`), `blackbox_core` wajib memanggil `spi_bus_initialize()` dengan `SPI_DMA_CH_AUTO` dan `max_transfer_sz >= 4000`, serta menahan semua pin CS HIGH. Untuk `I2C_NUM_0`, `blackbox_core` memanggil `i2c_new_master_bus()` dan meneruskan handle ke `mpu_cfg.existing_bus` (`manage_i2c_bus = false`) agar dapat berbagi dengan OLED (`driver/i2c_master.h`).

---

## 5. Hasil Verifikasi Phase 8B (29 November 2026)

> **Catatan Kejujuran:** Uji host *mocked* adalah simulasi perangkat lunak; kompilasi ESP-IDF membuktikan keterhubungan simbol dan biner untuk `esp32s3` — **bukan** verifikasi perangkat keras fisik (`UNVERIFIED ON HARDWARE`).

1. **Uji Regresi Host *Mocked* (`imu_integration_workbench/tests/run_imu_tests.ps1`, MinGW GCC `4.9.2`, `-std=c11 -Wall -Wextra -Werror`):**
   - **Exit Code `0`**, `0` warnings, **`9/9 passed, 0 failed` (SIMULATED / MOCKED)**:
     - `test_adxl345_valid_init_and_registers` (Mode 3, `max_transfer_sz=64`, register `0x31/0x2C/0x2D`, DMA 4-byte aligned, standby `0x00`).
     - `test_adxl345_invalid_config_and_clocks` (`NULL`, `SPI1_HOST`, clock `<100k`/`>5M`, GPIO invalid `22..25`/`49`, konflik 6 pasangan pin, batas clock `100k`/`5M`).
     - `test_adxl345_little_endian_decoding_and_mg` (`0xF2` framing, `±1g`, `+15996`, `-16000`, `INT16_MIN`/`MAX`).
     - `test_adxl345_lifecycle_rollback_and_ownership` (pre-init, repeat-init, DEVID mismatch rollback, register error rollback, `manage_spi_bus=false`, timestamp negatif, `self_test`, propagasi error `deinit`, re-init).
     - `test_mpu6050_valid_init_wakeup_and_registers` (`0x6B=0x01`, delay `>=35 ms` sebelum `0x1A=0x03`, `0x19=9`, `0x1B`, `0x1C`, settle `10 ms`, timeout `100 ms`, sleep `0x40`).
     - `test_mpu6050_invalid_config_and_range_regression` (`NULL`, addr `0x67`/`0x6A`, port/pin invalid, `sda==scl`, `existing_bus=NULL`, clock `<10k`/`>400k`, regresi enum invalid `accel_range`/`gyro_range` `{-1,4,99,255}` ditolak sebelum menyentuh I2C).
     - `test_mpu6050_big_endian_scaling_and_temp` (seluruh 4 rentang accel & 4 rentang gyro, vektor suhu `0/-3400/3400/INT16_MIN/INT16_MAX`).
     - `test_mpu6050_lifecycle_whoami_and_timeouts` (`WHO_AM_I` `0x00`/`0xFF`/`0x70` ditolak di `init` & `self_test`, partial init rollback, `existing_bus`, `ESP_ERR_TIMEOUT` tidak memutasi `out_sample`, propagasi error `deinit`).
     - `test_storage_contract_compatibility` (pemetaan sample ADXL345 + MPU6050 ke `bb_storage_sample_t`, `bb_storage_validate_event()`, `bb_storage_format_event_csv()`, dan penolakan `timestamp_us < 0`).
2. **Build & Linking ESP-IDF `v5.4.4` (`esp32s3`) Terisolasi (`imu_integration_workbench/esp_idf_verify`, build dir `$env:TEMP\bb_imu8b_build`):**
   - **Exit Code `0`**, `0` warnings pada `blackbox_imu_*`:
     - `blackbox_imu_verify.bin`: `265,072` byte (`blackbox_imu_verify.elf`: `4,473,092` byte).
     - `libblackbox_imu_spi.a`: `44,694` byte; `libblackbox_imu_i2c.a`: `53,638` byte; `libblackbox_storage.a`: `189,132` byte.
   - **Verifikasi Simbol ELF (`xtensa-esp32s3-elf-nm`):** Seluruh simbol publik dipertahankan pada `.text` (`T`): `bb_adxl345_init`, `bb_adxl345_deinit`, `bb_adxl345_read_sample`, `bb_adxl345_self_test`, `bb_mpu6050_init`, `bb_mpu6050_deinit`, `bb_mpu6050_read_sample`, `bb_mpu6050_self_test`, serta simbol `bb_storage_*`.
3. **Verifikasi Regresi Repositori Utama (`embedded-blackbox-storage-starter/`):**
   - `idf.py build` (`esp32s3`, ESP-IDF `v5.4.4`): **PASS (`exit code 0`)** — `embedded_blackbox.bin` `205,056` byte (`0x32100`), `libblackbox_storage.a` `189,180` byte.
   - `.\tests\run_tests.ps1`: **PASS (`exit code 0`)** — cross-compile `esp32s3` `0` warnings dan **`8/8 passed, 0 failed`** pada MinGW GCC `4.9.2` serta MATLAB `lcc64`.

---

## 6. Keterbatasan yang Tersisa & Langkah Impor Resmi

- **Keterbatasan Driver yang Sengaja Dipertahankan:**
  - Kedua driver masih memakai model *single-task ownership* (belum ada mutex internal untuk lifecycle `init`/`deinit`).
  - `bb_adxl345_self_test()` dan `bb_mpu6050_self_test()` adalah cek komunikasi + identitas chip + pembacaan sampel, bukan *electrostatic self-test*.
  - Belum ada pengujian pada chip ADXL345 dan MPU6050 fisik (`UNVERIFIED ON HARDWARE`).
- **Langkah Membuka Gerbang Impor ke Repositori:**
  1. Dapatkan konfirmasi tertulis atribusi **Abraham** vs **Dzikra** serta izin publikasi + lisensi untuk repositori publik `Legorvey/embedded-blackbox`.
  2. Salin hanya `components/blackbox_imu_spi/` dan `components/blackbox_imu_i2c/` dari `imu_integration_workbench/components/` ke `embedded-blackbox-storage-starter/components/` (dan migrasikan `imu_integration_workbench/tests/` ke `tests/`).
