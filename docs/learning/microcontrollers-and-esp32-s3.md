# Mikrokontroler & ESP32-S3

## 1. Konsep Dasar & Mekanisme Teknis
Mikrokontroler (*MCU*) menggabungkan CPU, RAM (SRAM), memori program (Flash), dan periferal (GPIO, SPI, I2C, Timer, Wi-Fi) dalam satu chip. **ESP32-S3** memiliki CPU **Xtensa LX7 dual-core** (hingga 240 MHz), pengendali **SPI2/SPI3** ber-DMA, **I2C**, **Wi-Fi 2.4 GHz**, serta bekerja mutlak pada tegangan logika **`3.3V`** (tidak toleran 5V).

## 2. Relevansi Langsung dengan Black Box
- Target resmi proyek di `sdkconfig.defaults` adalah `CONFIG_IDF_TARGET="esp32s3"`.
- **Dual-core:** Memungkinkan pemisahan antara task akuisisi sensor (`Core` yang direncanakan) dan task jaringan Wi-Fi/HTTP (`blackbox_interface`).
- **SPI1_HOST terlarang:** `SPI1_HOST` dipakai oleh flash internal ESP32-S3, sehingga `blackbox_storage.c` secara aktif menolaknya dan mewajibkan `SPI2_HOST` atau `SPI3_HOST`.
- **Anggaran Flash:** Build gabungan workbench mencapai `920,076` B, sehingga board fisik memerlukan Flash `>= 4 MiB` dengan partisi app `>= 2 MiB`.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Memakai pin strapping (`GPIO 0, 3, 45, 46`) atau pin Flash/Octal PSRAM (`GPIO 26..37`) untuk SD card/sensor.
- **Trade-off:** Mengaktifkan Wi-Fi SoftAP memudahkan unduhan nirkabel, tetapi meningkatkan konsumsi daya puncak yang dapat memicu *brownout reset* jika catu daya 3.3V lemah.

## 4. Latihan Pemahaman
1. Mengapa `blackbox_storage_init()` menolak `SPI1_HOST`?
2. Mengapa varian ESP32-S3 dengan Octal PSRAM membatasi pilihan GPIO?

**Bacaan Terkait:** [`../hardware/esp32-s3-and-inventory.md`](../hardware/esp32-s3-and-inventory.md) · [`../hardware/gpio-and-bus-mapping.md`](../hardware/gpio-and-bus-mapping.md)
