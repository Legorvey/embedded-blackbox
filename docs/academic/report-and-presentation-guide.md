# Kerangka Laporan, Panduan Presentasi & Rencana Demo

## 1. Kerangka Laporan Teknis yang Disarankan

1. **Pendahuluan & Latar Belakang:** Masalah *continuous logging* pada microSD dan solusi *event-based recording* (`pre-event` + `post-event`).
2. **Arsitektur Sistem & Pembagian 5 Modul:** Diagram blok 5 modul (`Core`, `IMU SPI`, `IMU I2C`, `Storage`, `Interface`), topologi bus `SPI2/SPI3/I2C`, dan alur FreeRTOS.
3. **Implementasi per Modul (Jujur sesuai status):**
   - `blackbox_storage` (`.TMP`→`.CSV`, CRC-32, mutex statis, *reader lease*).
   - `blackbox_imu_spi` & `blackbox_imu_i2c` (hardening workbench).
   - `blackbox_interface` & `bb_oled_ssd1306` opsional (SoftAP, HTTP chunked).
   - `blackbox_core` (kontrak rencana jika belum selesai, atau implementasi aktual jika sudah selesai).
4. **Verifikasi & Pembahasan:** Pisahkan tegas hasil **host/mock test** (`9/9`, `9/9`, `16/16`), **cross-compile/ELF build** (`205 KB` / `920 KB`), dan **status hardware fisik** (`UNVERIFIED ON HARDWARE` bila belum diuji).

## 2. Rencana Demo (Jika Hardware Sudah Tersedia)

1. Tunjukkan koneksi SoftAP `BlackBox_ESP32S3` dan halaman `GET /`.
2. Berikan guncangan fisik pada sensor → tunjukkan perubahan state ke `RECORDING` dan pertambahan `event_count`.
3. Unduh berkas `E*.CSV` lewat browser/HTTP dan verifikasi isinya (header metadata, satuan `mg`/`mdps`, dan footer CRC-32).
