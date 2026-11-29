# Prosedur Hardware Bring-Up (Bertahap & Aman)

> Jangan langsung menyalakan seluruh sistem gabungan. Lakukan bring-up per subsistem untuk mengisolasi masalah kabel, suplai daya `3.3V`, dan konflik pin. Sumber detail Storage ada di `docs/07-HARDWARE-BRINGUP-CHECKLIST.md`.

## Tahap 0 â€” Inspeksi Visual & Multimeter (Sebelum Daya Masuk)

1. Konfirmasi varian board ESP32-S3 (cek apakah memakai **Octal PSRAM** yang mengunci GPIO `33..37`).
2. Pastikan tidak ada pin `5V` terhubung ke jalur sinyal `3.3V` ESP32-S3, SD card, ADXL345, atau MPU6050.
3. Cek kontinuitas `GND` bersama (*common ground*) antara ESP32-S3 dan seluruh modul.

## Tahap 1 â€” Bring-Up ESP32-S3 Kosong & USB Serial

1. Hubungkan ESP32-S3 tanpa periferal eksternal.
2. Verifikasi port COM/serial dan output log `idf.py monitor` terbaca bersih.

## Tahap 2 â€” Bring-Up Periferal Terisolasi

1. **microSD (`blackbox_storage`):** Pasang pin SPI (`SPI2_HOST`) + pull-up `SD_CS`, turunkan `max_freq_khz` ke `4000â€“10000` kHz untuk kabel jumper awal, jalankan `bb_storage_init()` + `bb_storage_self_test()`.
2. **MPU6050 (`blackbox_imu_i2c`):** Uji koneksi I2C (`SDA`, `SCL`, `0x68`), verifikasi `WHO_AM_I == 0x68` dan pembacaan gravitasi sumbu-Z mendekati `Â±1000 mg` saat diam.
3. **ADXL345 (`blackbox_imu_spi`):** Uji SPI Mode 3 (`SPI3_HOST`), verifikasi `DEVID == 0xE5` dan pembacaan statis mendekati `Â±1000 mg`.
4. **Interface + OLED Opsional:** Verifikasi Wi-Fi SoftAP `BlackBox_ESP32S3` dapat diakses laptop/ponsel tanpa *brownout reset*.

## Tahap 3 â€” Uji Gabungan

- Jalankan penulisan event ke microSD bersamaan dengan Wi-Fi SoftAP aktif dan pantau log untuk memastikan tidak ada *brownout*, error CRC-32, atau kegagalan I2C/SPI.
