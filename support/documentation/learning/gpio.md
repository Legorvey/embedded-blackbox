# GPIO (General-Purpose Input/Output)

## 1. Konsep Dasar & Mekanisme Teknis
**GPIO** adalah pin digital serbaguna pada mikrokontroler yang dapat dikonfigurasi sebagai input (membaca tombol/interupsi), output (menyalakan LED, mengendalikan *Chip Select* SPI), atau dialihkan fungsinya (*GPIO matrix*) ke periferal internal seperti SPI dan I2C. Pada ESP32-S3, level logika HIGH adalah `3.3V` dan LOW adalah `0V`.

## 2. Relevansi Langsung dengan Black Box
- `blackbox_interface` memakai `BB_LED_GPIO` (placeholder Kconfig `GPIO_NUM_2`) sebagai indikator status (`RECORDING` menyala terus, `IDLE`/`FAULT` berkedip).
- `blackbox_storage` dan `blackbox_imu_spi` memakai pin GPIO sebagai jalur **CS (Chip Select)** dan sinyal SPI.
- `blackbox_storage.c` memvalidasi pin via `is_valid_esp32s3_gpio()` agar tidak menimpa pin strapping/flash/duplikat.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Menghubungkan sinyal `5V` ke pin GPIO ESP32-S3, atau memakai pin yang terhubung ke Flash/PSRAM internal.
- **Trade-off:** *GPIO Matrix* ESP32-S3 fleksibel memetakan SPI/I2C ke hampir semua pin valid, tetapi pada frekuensi sangat tinggi (>20 MHz) pin *IO_MUX* bawaan lebih optimal secara sinyal.

## 4. Latihan Pemahaman
1. Mengapa `BB_STORAGE_CONFIG_DEFAULT()` menyetel semua pin ke `GPIO_NUM_NC` (`-1`)?
2. Apa akibatnya jika dua periferal tidak sengaja dikonfigurasi pada nomor GPIO yang sama?

**Bacaan Terkait:** [`../hardware/gpio-and-bus-mapping.md`](../hardware/gpio-and-bus-mapping.md) · [`spi.md`](./spi.md)
