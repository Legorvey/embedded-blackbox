# Pemetaan GPIO & Aturan Pin ESP32-S3

> **PERINGATAN:** Seluruh pin hardware fisik untuk proyek **DC Power Glitch Blackbox** berstatus **`TBD` / `UNVERIFIED ON HARDWARE`**. Jangan menghubungkan kabel atau mem-flash firmware sebelum skematik board ESP32-S3 fisik terkonfirmasi.

---

## 1. Status Pin Saat Ini (Kode Aktual vs Rencana)

| Subsistem | Bus / Fungsi | Nilai di Kode / Rencana | Status Fisik |
|---|---|---|---|
| **Storage (`blackbox_storage`)** | `SPI2_HOST` (`MOSI`, `MISO`, `SCLK`, `CS`) | Semua **`GPIO_NUM_NC` (`-1`)** di `BB_STORAGE_CONFIG_DEFAULT()` | **`TBD`** (starter `main/main.c` aman keluar dini) |
| **Fast ADC (`blackbox_adc_spi`)** | `SPI3_HOST` (`MOSI`, `MISO`, `SCLK`, `CS`) | Belum ada kode (`PLANNED`) | **`TBD`** |
| **Power + OLED (`blackbox_power_i2c` & `SSD1306`)** | `I2C_NUM_0` (`SDA`, `SCL`, alamat `0x40` & `0x3C`) | Belum ada driver INA219 (`PLANNED`); OLED berbagi `existing_bus` | **`TBD`** |
| **Interface (`blackbox_interface`)** | Status LED | Kconfig placeholder di workbench: `GPIO_NUM_2` | `UNVERIFIED` |

*(Catatan historis: workbench IMU lokal menggunakan contoh default `SPI3_HOST` `11/13/12/10` dan `I2C_NUM_0` `8/9`—nilai tersebut milik arsitektur Motion dan tetap `UNVERIFIED ON HARDWARE`.)*

---

## 2. Pin yang Dilarang / Wajib Dihindari pada ESP32-S3

Fungsi `is_valid_esp32s3_gpio()` di `components/blackbox_storage/blackbox_storage.c` secara aktif menolak pin tidak aman:
- **GPIO `22..25`:** Tidak tersedia sebagai GPIO umum pada paket ESP32-S3 standar.
- **GPIO `26..32`:** Terhubung ke **SPI Flash internal** (serta **GPIO `33..37`** pada varian **Octal PSRAM** — wajib dicek sesuai varian board fisik!).
- **Strapping Pins (`GPIO 0, 3, 45, 46`):** Menentukan mode boot/tegangan Flash saat reset; jangan digunakan untuk `CS` atau jalur SD.
- **USB-JTAG/Serial (`GPIO 19, 20`):** Dipakai untuk komunikasi USB native ESP32-S3.
- **GPIO `>= 49` atau `< 0`:** Di luar rentang GPIO valid ESP32-S3.
