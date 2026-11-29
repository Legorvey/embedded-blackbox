# Periferal, Sensor & Catatan Kompatibilitas

## 1. Kartu microSD (SDSPI)

- **Antarmuka:** SPI Mode 0 melalui `sdspi_host` (`SPI2_HOST`), kecepatan default `20 MHz` (`SDMMC_FREQ_DEFAULT = 20000` kHz; turunkan ke `4000–10000` kHz saat kabel jumper breadboard panjang).
- **Format:** FAT32. `format_if_mount_failed` **wajib `false`** untuk mencegah penghapusan data tak sengaja.

## 2. ADXL345 (`blackbox_imu_spi`)

- **Jenis:** Akselerometer 3-sumbu (tanpa giroskop).
- **Antarmuka:** SPI Mode 3 (`CPOL=1, CPHA=1`), `2 MHz`, `DEVID` register `0x00` harus mengembalikan `0xE5`.
- **Konfigurasi Driver:** `100 Hz`, `FULL_RES ±16g` (`256 LSB/g` ≈ `3.9 mg/LSB`). Output dikonversi ke integer `mg` (`int32_t`).

## 3. MPU6050 (`blackbox_imu_i2c`)

- **Jenis:** IMU 6-DOF (akselerometer 3-sumbu + giroskop 3-sumbu + sensor suhu).
- **Antarmuka:** I2C (`400 kHz`), alamat default `0x68` (`AD0 = LOW`), `WHO_AM_I` (`0x75`) harus `0x68`.
- **Konfigurasi Driver:** `100 Hz` (`DLPF=3`, `SMPLRT_DIV=9`), default `±8g` dan `±500 dps`, burst read 14 byte. Output dikonversi ke `mg` dan `mdps`.

## 4. Catatan Kompatibilitas MPU9250 (Pertimbangan Hardware)

> **Catatan:** MPU9250 **tidak** digunakan dalam kode driver saat ini (`blackbox_imu_i2c` memeriksa `WHO_AM_I == 0x68` khusus MPU6050). Bagian ini hanya mencatat pertimbangan kompatibilitas bila modul fisik di pasaran ternyata berupa MPU9250 atau kloningnya:
- MPU9250 adalah IMU 9-DOF (MPU6500 + magnetometer AK8963) dengan `WHO_AM_I` **`0x71`** (bukan `0x68`).
- Jika modul fisik yang dibeli ternyata MPU9250, `bb_mpu6050_init()` akan **gagal** pada pemeriksaan `WHO_AM_I == 0x68` kecuali driver diperbarui secara eksplisit setelah konfirmasi tim.

## 5. OLED SSD1306 (`bb_oled_ssd1306`, Opsional)

- **Antarmuka:** I2C (`0x3C` atau `0x3D`), resolusi `128x64` (`1024 B` framebuffer) atau `128x32`.
- **Integrasi:** Menggunakan `driver/i2c_master.h` dan wajib berbagi `i2c_master_bus_handle_t` melalui `existing_bus` jika berada di `I2C_NUM_0` bersama MPU6050.
