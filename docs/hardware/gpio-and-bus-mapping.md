# Pemetaan GPIO & Aturan Pin ESP32-S3

> **PERINGATAN:** Seluruh pemetaan pin di bawah ini mencerminkan **nilai default di kode sumber** atau status **`TBD`**. Jangan menyambungkan kabel atau mem-flash tanpa memverifikasi skematik board ESP32-S3 fisik Anda.

## 1. Status Pin Saat Ini di Kode Sumber

| Subsistem | Bus / Fungsi | Nilai di Kode Saat Ini | Status Fisik |
|---|---|---|---|
| **Storage (`blackbox_storage`)** | `SPI2_HOST` (`MOSI`, `MISO`, `SCLK`, `CS`) | Semua **`GPIO_NUM_NC` (`-1`)** di `BB_STORAGE_CONFIG_DEFAULT()` | **`TBD`** (Starter sengaja tidak menyetel pin) |
| **IMU SPI (`blackbox_imu_spi`)** | `SPI3_HOST` | Default header: `MOSI=11`, `MISO=13`, `SCLK=12`, `CS=10` | `UNVERIFIED ON HARDWARE` |
| **IMU I2C (`blackbox_imu_i2c`)** | `I2C_NUM_0` | Default header: `SDA=8`, `SCL=9` | `UNVERIFIED ON HARDWARE` |
| **Interface (`blackbox_interface`)** | Status LED | Kconfig default: `GPIO_NUM_2` | `UNVERIFIED` (placeholder) |
| **OLED (`bb_oled_ssd1306`)** | `I2C_NUM_0` | Berbagi `existing_bus` dengan MPU6050 (pin `SDA`/`SCL` sama) | `TBD / OPSIONAL` |

## 2. Pin yang Dilarang / Wajib Dihindari pada ESP32-S3

Fungsi `is_valid_esp32s3_gpio()` di `blackbox_storage.c` secara aktif menolak pin tidak aman:
- **GPIO `22..25`:** Tidak tersedia sebagai GPIO umum pada paket ESP32-S3 standar.
- **GPIO `26..32`:** Umumnya terhubung ke **SPI Flash internal** (dan GPIO `33..37` pada varian **Octal PSRAM** — wajib dicek sesuai varian modul ESP32-S3!).
- **Strapping Pins (`GPIO 0, 3, 45, 46`):** Menentukan mode boot/tegangan flash saat reset; jangan dipakai untuk CS/SD yang dapat menarik level logika saat boot.
- **USB-JTAG/Serial (`GPIO 19, 20`):** Dipakai untuk USB native ESP32-S3.
- **GPIO `>= 49` atau `< 0`:** Di luar rentang GPIO valid ESP32-S3.
