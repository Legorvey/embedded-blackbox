# ESP32-S3, Inventaris Hardware & Persyaratan Listrik

## 1. Inventaris Hardware & Status Konfirmasi

| Komponen | Model / Varian | Status Ketersediaan Fisik | Catatan Teknis |
|---|---|---|---|
| **Mikrokontroler** | ESP32-S3 (varian board/Flash/PSRAM **`TBD`**) | `TBD / UNVERIFIED` | `CONFIG_IDF_TARGET="esp32s3"`; build gabungan membutuhkan Flash `>= 4 MiB`. |
| **Sensor IMU I2C** | MPU6050 (alamat `0x68`) | `TBD / UNVERIFIED` | Driver `blackbox_imu_i2c` siap di workbench. |
| **Sensor IMU SPI** | ADXL345 (`DEVID = 0xE5`) | `TBD / UNVERIFIED` | Driver `blackbox_imu_spi` siap di workbench. |
| **Penyimpanan** | Modul microSD SPI + kartu microSD (FAT32) | `TBD / UNVERIFIED` | Wajib mendukung logika `3.3V` langsung atau level-shifter yang tepat. |
| **Display Lokal** | OLED SSD1306 I2C (`0x3C`, `128x64`) | `TBD / OPSIONAL` | Driver `bb_oled_ssd1306` di workbench nonaktif secara default (`CONFIG_BB_INTERFACE_OLED_ENABLE=n`). |
| **Indikator LED** | LED status | `TBD / UNVERIFIED` | Placeholder di kode Interface: `GPIO_NUM_2` (wajib dicek terhadap LED onboard board fisik). |

## 2. Persyaratan Listrik & Daya

- **Level Logika 3.3V:** Seluruh GPIO ESP32-S3 bekerja pada **`3.3V`** (bukan 5V-tolerant). Modul sensor dan microSD harus menggunakan suplai dan sinyal logika `3.3V` yang aman.
- **Lonjakan Arus Wi-Fi + microSD:** Wi-Fi SoftAP TX dan penulisan microSD dapat menarik arus puncak ratusan mA secara bersamaan. Catu daya USB murah atau regulator 3.3V onboard yang lemah berisiko memicu **brownout reset** saat penulisan FATFS berlangsung.
- **Pull-up Eksternal:**
  - Jalur **I2C** (`SDA`, `SCL`) pada 400 kHz membutuhkan pull-up `3.3V` (umumnya 4.7 kΩ; banyak modul breakout sudah memilikinya—hindari pull-up ganda berlebihan).
  - Jalur **`SD_CS`** membutuhkan pull-up eksternal ke `3.3V` (mis. 10 kΩ) terutama jika berbagi bus SPI agar kartu SD tidak merespons noise saat boot.
