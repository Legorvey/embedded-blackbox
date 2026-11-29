# Rencana Uji Perangkat Keras Fisik (*Hardware Test Plan*)

Rencana ini dijalankan **hanya setelah** board ESP32-S3, pinout GPIO, dan komponen fisik dikonfirmasi sesuai [`../hardware/hardware-bringup.md`](../hardware/hardware-bringup.md).

| ID Uji | Skenario Uji Fisik | Kriteria Lulus |
|---|---|---|
| **HW-01** | Mount microSD & `bb_storage_self_test()` pada `SPI2_HOST` | `ESP_OK`, file `BBTEST00` tertulis & terhapus bersih tanpa error FATFS. |
| **HW-02** | Baca stasioner MPU6050 (`0x68`) & ADXL345 (`DEVID=0xE5`) | Z-axis terbaca ~`±1000 mg`, tidak ada timeout I2C/SPI selama 60 detik. |
| **HW-03** | Rekam event penuh 2000 sampel (`E0000001.CSV`) | File terbaca di PC/card reader dan lolos `bb_storage_verify_event_file()`. |
| **HW-04** | Koneksi Wi-Fi SoftAP `BlackBox_ESP32S3` + unduh CSV saat idle & saat event | Browser mengunduh CSV utuh tanpa *brownout reset* atau *watchdog timeout*. |
| **HW-05** | *(Opsional)* OLED SSD1306 + MPU6050 berbagi `I2C_NUM_0` | OLED menampilkan status tanpa mengganggu sampling 100 Hz MPU6050. |
