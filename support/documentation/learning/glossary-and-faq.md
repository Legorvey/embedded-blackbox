# Glosarium & FAQ Proyek Black Box

## 1. Glosarium Singkat

| Istilah | Arti dalam Proyek Black Box |
|---|---|
| **Pre-event / Post-event** | Sampel 5 detik sebelum pemicu (dari ring buffer RAM) dan 5 detik sesudah pemicu. |
| **`mg` & `mdps`** | *Milli-g* (`1000 mg = 1 g`) untuk akselerasi; *milli-deg/s* (`1000 mdps = 1 deg/s`) untuk giroskop. |
| **SDSPI** | Mode komunikasi kartu microSD melalui bus SPI (`SPI2_HOST`). |
| **VFS & FATFS** | *Virtual File System* + driver sistem berkas FAT32 sehingga `fopen`/`fread` C bekerja di `/sdcard`. |
| **`fsync()`** | Memaksa cache data & metadata file ditulis ke kartu fisik sebelum `rename(.TMP -> .CSV)`. |
| **Reader Lease** | Mekanisme Phase 11 agar HTTP download membaca file di luar mutex Storage sambil mencegah `deinit()` prematur. |
| **SoftAP** | Mode Wi-Fi di mana ESP32-S3 menjadi *access point* (`BlackBox_ESP32S3`). |
| **`TBD` / `UNVERIFIED ON HARDWARE`** | Belum dikonfirmasi/diuji pada perangkat keras fisik ESP32-S3. |

## 2. Pertanyaan yang Sering Diajukan (FAQ)

- **Apakah sistem lengkap sudah berjalan di ESP32-S3 fisik?**  
  **Belum.** Semua pengujian saat ini adalah *host test* (simulasi/mock), cross-compile, dan ELF build. `blackbox_core` juga belum diterima.
- **Mengapa proyek tidak langsung memakai *DC Power Glitch Blackbox*?**  
  Itu masih usulan alternatif (*pending*). Tim Phase 11B merekomendasikan bertahan di *Motion Event Black Box* karena driver IMU dan integrasi workbench sudah matang.
- **Di mana kode `blackbox_storage` yang benar?**  
  Selalu di `components/blackbox_storage/`, **bukan** salinan lama di `blackbox_imu_sensors/`.
