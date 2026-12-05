# SPI (Serial Peripheral Interface)

## 1. Konsep Dasar & Mekanisme Teknis
**SPI** adalah bus komunikasi serial sinkron berkecepatan tinggi (*full-duplex*) menggunakan 4 jalur utama: **SCLK** (clock), **MOSI** (Master Out Slave In), **MISO** (Master In Slave Out), dan **CS** (Chip Select, aktif LOW) per perangkat. SPI memiliki 4 mode (`Mode 0..3`) berdasarkan polaritas (*CPOL*) dan fase (*CPHA*) clock.

## 2. Relevansi Langsung dengan Black Box
Proyek ini menggunakan dua perangkat SPI dengan kebutuhan berbeda:
- **microSD (`blackbox_storage`):** Berjalan pada **SPI Mode 0**, hingga `20 MHz`, memerlukan **DMA** (`max_transfer_sz >= 4000`), disarankan pada **`SPI2_HOST`**.
- **ADXL345 (`blackbox_imu_spi`):** Berjalan pada **SPI Mode 3**, `2 MHz`, paket kecil (`max_transfer_sz = 64`), default **`SPI3_HOST`**.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Membiarkan `CS` perangkat lain mengambang (*floating*) saat inisialisasi kartu SD, atau berbagi satu bus SPI tanpa memperhatikan perbedaan Mode 0 vs Mode 3 dan ukuran `max_transfer_sz` DMA.
- **Trade-off:** Memisahkan `SPI2_HOST` (SD) dan `SPI3_HOST` (ADXL345) memakai lebih banyak pin GPIO, tetapi menghilangkan kontensi bus dan risiko latensi `sdspi_host` mengganggu sampling 100 Hz.

## 4. Latihan Pemahaman
1. Mengapa ADXL345 dan microSD disarankan memakai host SPI terpisah (`SPI3_HOST` vs `SPI2_HOST`)?
2. Apa fungsi resistor pull-up pada jalur `SD_CS`?

**Bacaan Terkait:** [`i2c.md`](./i2c.md) · [`../architecture/bus-topology-and-resources.md`](../architecture/bus-topology-and-resources.md)
