# Tanggung Jawab Tim & Kepemilikan Modul

> **Prinsip Jujur:** Dokumen ini memisahkan tegas penugasan yang terkonfirmasi dan item yang masih `TBD`. Tidak ada penugasan baru untuk driver Power yang dikarang tanpa konfirmasi tim.

| Anggota | Status | Modul / Tanggung Jawab (DC Power Glitch Blackbox) | Lokasi Bukti / Catatan |
|---|---|---|---|
| **Aditya** | **Terkonfirmasi** | **Storage (`blackbox_storage`)** — microSD, SDSPI, FATFS, VFS, CRC-32, *reader-lease*, & rencana adaptasi `CSV v2` Power | [`components/blackbox_storage/`](../../components/blackbox_storage/README.md) |
| **Trialdy** | **Terkonfirmasi** *(kode belum tersedia di workspace)* | **Core (`blackbox_core`)** — FreeRTOS dual-core, akuisisi 500 Hz, *ring/snapshot buffer*, detektor glitch, Writer Queue, penyusun ConOps & SRS | *Belum ada kode di workspace* |
| **Fakih** | **Terkonfirmasi** | **Interface (`blackbox_interface`)** — Wi-Fi SoftAP, HTTP Server, LED, & adaptasi telemetri listrik + OLED | Asli di `blackbox_interface/`, *hardened* IDF v5.4.4 di `interface_integration_workbench/` *(git-ignored)* |
| **Abraham** | **Driver Power `TBD`** *(Pengirim paket historis dual-IMU)* | Mengirim `blackbox_imu_spi` (ADXL345) & `blackbox_imu_i2c` (MPU6050) pada arsitektur Motion sebelumnya | Asli di `blackbox_imu_sensors/`, *hardened* di `imu_integration_workbench/` *(git-ignored)* |
| **Dzikra** | **Audit `blackbox_imu/` Selesai (Power PIC `TBD`)** | Mengirim `blackbox_imu/` (driver MPU6050 I2C `LEGACY_MOTION_ONLY`; `.c`/`.h` identik dengan `blackbox_imu_sensors/`). Penugasan driver Power (`blackbox_adc_spi` MCP3008 / `blackbox_power_i2c` INA219) & atribusi/lisensi masih `TBD` | Asli di `blackbox_imu/` *(local-only, git-ignored)* |
