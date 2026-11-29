# Datasheet Resmi, Dokumentasi ESP-IDF & Atribusi

## 1. Dokumentasi Resmi Espressif & FreeRTOS

- **ESP-IDF Programming Guide v5.4.4 (Target `esp32s3`):**
  - SPI Master & SDSPI Host Driver (`esp_driver_spi`, `esp_driver_sdspi`)
  - I2C Master Driver (`driver/i2c_master.h` â€” API baru ESP-IDF v5)
  - Virtual File System (VFS) & FATFS (`esp_vfs_fat.h`)
  - Wi-Fi SoftAP (`esp_wifi.h`, `esp_netif.h`) & HTTP Server (`esp_http_server.h`)
- **FreeRTOS Kernel Documentation:** Tasks (`vTaskDelayUntil`), Queues, Static Mutexes (`xSemaphoreCreateMutexStatic`), dan Critical Sections (`portMUX_TYPE`).

## 2. Datasheet Perangkat Keras & Standar

- **Espressif ESP32-S3 Series Datasheet:** Batas tegangan `3.3V`, GPIO matrix, strapping pins, dan pin Flash/Octal PSRAM.
- **Analog Devices ADXL345 Datasheet:** Register `DEVID` (`0x00` = `0xE5`), SPI Mode 3, `FULL_RES Â±16g` (`256 LSB/g`).
- **InvenSense MPU-6000 / MPU-6050 Register Map & Datasheet:** Register `WHO_AM_I` (`0x75` = `0x68`), `DLPF`, `SMPLRT_DIV`, skala akselerometer/giroskop.
- **Solomon Systech SSD1306 Datasheet:** Kontroler OLED I2C `128x64` (*opsional*).
- **IEEE 802.3 CRC-32:** Polinomial standar `0xEDB88320` (*reflected*).

## 3. Batas Atribusi & Lisensi Proyek

- Kode kanonis `blackbox_storage` milik **Aditya** berada di repositori ``.
- Kode kontributor lain (`blackbox_imu_sensors/`, `blackbox_interface/`) tetap berada di ruang kerja lokal dengan atribusi masing-masing (**Abraham**, **Dzikra** *pending*, **Fakih**) menunggu persetujuan publikasi dan lisensi resmi.
