# Datasheet Resmi, Dokumentasi ESP-IDF & Atribusi

## 1. Dokumentasi Resmi Espressif & FreeRTOS

- **ESP-IDF Programming Guide v5.4.4 (Target `esp32s3`):**
  - SPI Master & SDSPI Host Driver (`esp_driver_spi`, `esp_driver_sdspi`)
  - I2C Master Driver (`driver/i2c_master.h` — API baru ESP-IDF v5)
  - General Purpose Timer (`driver/gptimer.h`) & High-Resolution Timer (`esp_timer.h`)
  - Virtual File System (VFS) & FATFS (`esp_vfs_fat.h`)
  - Wi-Fi SoftAP (`esp_wifi.h`, `esp_netif.h`) & HTTP Server (`esp_http_server.h`)
- **FreeRTOS Kernel Documentation:** Tasks (`vTaskDelayUntil`, `xTaskNotifyFromISR`), Queues, Static Mutexes (`xSemaphoreCreateMutexStatic`), dan Critical Sections (`portMUX_TYPE`).

## 2. Datasheet Perangkat Keras & Standar (DC Power Glitch Blackbox)

- **Espressif ESP32-S3 Series Datasheet:** Batas tegangan `3.3V`, GPIO matrix, strapping pins, dan pin Flash/Octal PSRAM.
- **Microchip MCP3008 Datasheet:** 10-bit SAR ADC, antarmuka SPI 3-byte, batas clock `1.35 MHz @ 2.7V` (target `1 MHz @ 3.3V`), waktu *sample-and-hold*.
- **Texas Instruments INA219 Datasheet:** *Zero-drift, bidirectional current/power monitor*, rentang bus `0–26 V`, register kalibrasi `0x05`, resolusi bus `4 mV/LSB`.
- **Solomon Systech SSD1306 Datasheet:** Kontroler OLED I2C `128x64` (`0x3C`).
- **IEEE 802.3 CRC-32:** Polinomial standar `0xEDB88320` (*reflected*).

## 3. Datasheet Historis (Motion Event Black Box — *Superseded*)

- **Analog Devices ADXL345 Datasheet:** `DEVID = 0xE5`, SPI Mode 3, `FULL_RES ±16g`.
- **InvenSense MPU-6050 Register Map & Datasheet:** `WHO_AM_I = 0x68`, 6-DOF IMU.

## 4. Batas Atribusi & Lisensi Proyek

- Kode kanonis `blackbox_storage` milik **Aditya** berada di repositori `components/blackbox_storage/`.
- ConOps & SRS *DC Power Glitch Blackbox* merupakan kontribusi **Trialdy** yang diringkas secara aman untuk dokumentasi publik.
- Kode kontributor di `blackbox_imu_sensors/`, `blackbox_interface/`, `imu_integration_workbench/`, dan `interface_integration_workbench/` tetap berada di ruang kerja lokal (*git-ignored*) dengan atribusi masing-masing (**Abraham**, **Dzikra** *pending*, **Fakih**) menunggu persetujuan publikasi dan lisensi resmi.
