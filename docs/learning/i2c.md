# I2C (Inter-Integrated Circuit)

## 1. Konsep Dasar & Mekanisme Teknis
**I2C** adalah bus komunikasi serial 2-kabel (*open-drain*): **SDA** (data) dan **SCL** (clock), yang mewajibkan resistor **pull-up** ke `3.3V`. Setiap perangkat *slave* memiliki alamat 7-bit unik (mis. `0x68` untuk MPU6050, `0x3C` untuk OLED SSD1306).

## 2. Relevansi Langsung dengan Black Box
- `blackbox_imu_i2c` (MPU6050) dan `bb_oled_ssd1306` (OLED opsional) menggunakan API baru ESP-IDF v5 **`driver/i2c_master.h`** pada `I2C_NUM_0` (`400 kHz`).
- Keduanya mendukung `manage_i2c_bus = false` + `existing_bus` (`i2c_master_bus_handle_t`) sehingga satu bus fisik I2C dapat dipakai bersama tanpa konflik inisialisasi.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mencampur driver warisan `driver/i2c.h` dengan `driver/i2c_master.h` (memicu error runtime ESP-IDF v5), lupa pull-up eksternal, atau memasang dua perangkat dengan alamat I2C sama.
- **Trade-off:** I2C hanya butuh 2 pin (hemat GPIO dibanding SPI), tetapi kecepatannya lebih rendah (`100–400 kHz`) dan lebih sensitif terhadap kapasitansi kabel panjang.

## 4. Latihan Pemahaman
1. Mengapa `bb_mpu6050_config_t` dan `bb_oled_ssd1306_config_t` menyediakan field `existing_bus`?
2. Mengapa bus I2C membutuhkan resistor pull-up?

**Bacaan Terkait:** [`spi.md`](./spi.md) · [`../modules/imu-i2c/README.md`](../modules/imu-i2c/README.md)
