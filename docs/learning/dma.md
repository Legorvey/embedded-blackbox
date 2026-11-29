# DMA (*Direct Memory Access*)

## 1. Konsep Dasar & Mekanisme Teknis
**DMA** memungkinkan periferal (seperti pengendali SPI) memindahkan blok data langsung antara periferal dan RAM tanpa keterlibatan CPU pada setiap byte. CPU cukup menyiapkan deskriptor transfer lalu mengerjakan task lain atau menunggu interupsi selesai. Buffer DMA di ESP32-S3 wajib berada di memori internal yang *DMA-capable* (ditandai `DMA_ATTR`) dan rata kata (*word-aligned*).

## 2. Relevansi Langsung dengan Black Box
- **microSD (`blackbox_storage`):** SDSPI mewajibkan `SPI_DMA_CH_AUTO` dan `max_transfer_sz >= 4000` agar transfer blok FATFS (512 B per sektor atau multi-sektor) berjalan cepat dan tidak membebani CPU.
- **ADXL345 (`blackbox_imu_spi`):** Di `imu_integration_workbench/`, buffer transaksi SPI ditandai `DMA_ATTR` statis.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Menginisialisasi bus SPI bersama dengan `max_transfer_sz = 64` (cukup untuk IMU, tetapi gagal untuk SDSPI), atau memakai buffer di stack/PSRAM yang tidak *DMA-capable*.
- **Trade-off:** Untuk paket sensor kecil (6 byte), overhead setup DMA hampir sama dengan mode polling, tetapi wajib diaktifkan jika bus juga melayani perangkat transfer besar.

## 4. Latihan Pemahaman
1. Mengapa `blackbox_storage` mensyaratkan `max_transfer_sz >= 4000` saat inisialisasi SPI DMA?
2. Apa fungsi atribut `DMA_ATTR` pada buffer SPI?

**Bacaan Terkait:** [`spi.md`](./spi.md) · [`memory-management.md`](./memory-management.md)
