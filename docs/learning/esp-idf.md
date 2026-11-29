# ESP-IDF v5.4.4 (Espressif IoT Development Framework)

## 1. Konsep Dasar & Mekanisme Teknis
**ESP-IDF** adalah framework pengembangan resmi berbasis C dan FreeRTOS untuk chip ESP32. Berbeda dengan Arduino yang membungkus banyak hal di balik layar, ESP-IDF memberi kontrol eksplisit atas konfigurasi kernel (`sdkconfig`), tabel partisi flash, driver DMA (`esp_driver_spi`, `esp_driver_i2c`), VFS/FATFS, dan `esp_http_server`.

## 2. Relevansi Langsung dengan Black Box
- **Versi Standar Proyek:** **ESP-IDF `v5.4.4`**.
- **Pelajaran Integrasi (Phase 9):** Kiriman awal `blackbox_interface` memakai PlatformIO dengan `sdkconfig` ESP-IDF `6.1.0` (`CONFIG_FREERTOS_HZ=100`, `CONFIG_FATFS_FS_LOCK=0`). Di `interface_integration_workbench/`, proyek dimigrasikan ke native ESP-IDF `v5.4.4` dengan `CONFIG_FREERTOS_HZ=1000` dan `CONFIG_FATFS_FS_LOCK=16`.
- **Driver I2C Baru:** ESP-IDF v5 menggunakan `driver/i2c_master.h` (tidak boleh dicampur dengan `driver/i2c.h` warisan).

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mencampur versi ESP-IDF antar anggota tim atau mengedit `sdkconfig` hasil generate tanpa menyelaraskan `sdkconfig.defaults`.
- **Trade-off:** Kurva belajar ESP-IDF lebih curam daripada Arduino, tetapi wajib untuk kestabilan FreeRTOS, VFS/FATFS, dan manajemen memori proyek multi-modul.

## 4. Latihan Pemahaman
1. Mengapa `CONFIG_FREERTOS_HZ=1000` lebih baik daripada `100` untuk sampling 100 Hz?
2. Mengapa `driver/i2c.h` dan `driver/i2c_master.h` tidak boleh dipakai bersamaan?

**Bacaan Terkait:** [`cmake.md`](./cmake.md) · [`../development/environment-and-build.md`](../development/environment-and-build.md)
