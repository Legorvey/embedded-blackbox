# Tanggung Jawab Tim & Kepemilikan Modul

> **Prinsip Jujur:** Dokumen ini memisahkan tegas penugasan yang terkonfirmasi, identifikasi dari kode sumber, dan hal yang belum terkonfirmasi (*pending*). Tidak ada pembagian tugas atau tenggat waktu yang dikarang.

| Anggota | Status | Modul / Tanggung Jawab | Lokasi Bukti Kode |
|---|---|---|---|
| **Aditya** | **Terkonfirmasi** | **Storage (`blackbox_storage`)** â€” microSD, SDSPI, FATFS, VFS, CRC-32, *reader lease* | `components/blackbox_storage/` |
| **Trialdy** | **Terkonfirmasi** *(kode belum diterima)* | **Core (`blackbox_core`)** â€” FreeRTOS, sampling 100 Hz, *rolling buffer*, deteksi event, writer queue | *Belum ada kode di workspace* *(juga pengusul proposal DC Power Glitch)* |
| **Fakih** | **Terkonfirmasi** | **Interface (`blackbox_interface`)** â€” Wi-Fi SoftAP, HTTP Server, LED, simulasi/kandidat OLED | Asli di `blackbox_interface/`, *hardened* IDF v5.4.4 di `interface_integration_workbench/` |
| **Abraham** | **Teridentifikasi sebagai pengirim paket IMU** | Mengirim paket dual-IMU (`blackbox_imu_spi` ADXL345 & `blackbox_imu_i2c` MPU6050) | Asli di `blackbox_imu_sensors/`, *hardened* di `imu_integration_workbench/` |
| **Dzikra** | **Belum Terkonfirmasi (*Pending*)** | Belum ada file terpisah atas nama Dzikra; pembagian aktual dengan Abraham wajib dikonfirmasi tim | *Belum ada file terpisah di workspace* |
