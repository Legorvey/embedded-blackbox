# Domain `modules/` — Dokumentasi Teknis per Modul

Setiap modul di workspace ini didokumentasikan berdasarkan kode sumber aktual yang tersedia, memisahkan secara jelas antara **kiriman asli kontributor**, **versi *hardened* di workbench**, **kode kanonis di repositori Git**, dan **modul yang masih `PLANNED`**.

| Modul | Sub-direktori | Pemilik | Status |
|---|---|---|---|
| **Storage (`blackbox_storage`)** | [`storage/`](./storage/README.md) | Aditya | `IMPLEMENTED` (di repo Git kanonis) |
| **IMU SPI (`blackbox_imu_spi` — ADXL345)** | [`imu-spi/`](./imu-spi/README.md) | Abraham *(pembagian dg Dzikra pending)* | `HARDENED (Workbench)` (asli di `blackbox_imu_sensors/`) |
| **IMU I2C (`blackbox_imu_i2c` — MPU6050)** | [`imu-i2c/`](./imu-i2c/README.md) | Abraham *(pembagian dg Dzikra pending)* | `HARDENED (Workbench)` (asli di `blackbox_imu_sensors/`) |
| **Interface (`blackbox_interface`)** | [`interface/`](./interface/README.md) | Fakih | `HARDENED (Workbench)` (asli di `blackbox_interface/`) |
| **OLED (`bb_oled_ssd1306`)** | [`oled/`](./oled/README.md) | Kandidat Phase 10 | `OPTIONAL / DISABLED BY DEFAULT` (workbench) |
| **Core (`blackbox_core`)** | [`core/`](./core/README.md) | Trialdy | `PLANNED / NOT IMPLEMENTED` (belum ada kode) |
