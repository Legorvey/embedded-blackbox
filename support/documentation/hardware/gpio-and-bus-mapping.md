# Pemetaan GPIO & Bus Hardware (Phase 13 — Trialdy Proposed Mapping)

> **Status:** `CONTRIBUTOR-SUPPLIED / UNVERIFIED ON HARDWARE`  
> **Peringatan Keselamatan:** Default `main/board_config.h` tetap menggunakan `GPIO_NUM_NC` dan `BB_ENABLE_OLED=0`. Profil `BB_PROFILE_TRIALDY_PROPOSED` hanya untuk uji compile/link (`DO NOT FLASH` sebelum verifikasi fisik).

## Tabel Pemetaan GPIO & Net Label EasyEDA

| Subsistem | Bus ESP32-S3 | Sinyal | GPIO | Net Label EasyEDA | Catatan / Status |
|---|---|---|---|---|---|
| **HW-203 microSD** | `SPI2_HOST` | CS | `GPIO10` | `SD_CS` | VCC 5V (perlu verifikasi regulator & logic-level 3.3V) |
| | | MOSI | `GPIO11` | `SD_MOSI` | |
| | | SCK | `GPIO12` | `SD_SCK` | |
| | | MISO | `GPIO13` | `SD_MISO` | |
| **BMI160 (6-axis)** | `SPI3_HOST` | CSB/CS | `GPIO4` | `BMI_CS` | Menggantikan ADXL345; INT1/INT2 NC |
| | | SDA/SDI | `GPIO5` | `BMI_MOSI` | VCC 3.3V |
| | | SCL/SCK | `GPIO6` | `BMI_SCK` | |
| | | SDO/SA0 | `GPIO7` | `BMI_MISO` | |
| **MPU6050 GY-521** | `I2C_NUM_0` | SDA | `GPIO17` | `MPU_SDA` | VCC 3.3V, AD0=GND (`0x68`), XDA/XCL/INT NC |
| | | SCL | `GPIO18` | `MPU_SCL` | |
| **OLED 0.91" 128x32** | `I2C_NUM_1` | SDA | `GPIO1` | `OLED_SDA` | VCC 3.3V; controller & alamat I2C perlu konfirmasi |
| | | SCL | `GPIO2` | `OLED_SCL` | Mengambil alih `GPIO2` dari LED eksternal |
| **Status LED** | — | — | `GPIO_NUM_NC` | — | Dinonaktifkan karena `GPIO2` dipakai `OLED_SCL` |

## Blocker Keselamatan Listrik & Bring-Up

1. **HW-203 microSD 5V vs 3.3V:** Pastikan modul HW-203 memiliki regulator onboard dan level-shifter yang aman untuk GPIO 3.3V ESP32-S3.
2. **OLED 0.91" 128x32:** Konfirmasi controller (SSD1306 vs SH1106/lainnya) dan alamat I2C (`0x3C` vs `0x3D`) melalui I2C scan.
3. **Varian Board ESP32-S3:** Konfirmasi varian Flash/PSRAM fisik dan pinout board sebelum flashing.
