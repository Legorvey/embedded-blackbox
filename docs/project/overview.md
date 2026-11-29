# Gambaran Umum Proyek — Embedded Event Black Box

## 1. Masalah yang Diselesaikan

Merekam data sensor gerak (akselerometer dan giroskop) secara terus-menerus (*continuous logging*) ke kartu microSD menimbulkan tiga masalah klasik pada sistem tertanam:
1. **Pemborosan Kapasitas & Keausan Flash:** Ribuan sampel "diam/normal" ditulis terus-menerus, mempercepat keausan sel NAND flash pada microSD.
2. **Latensi & Kontensi:** Operasi tulis SD card dapat memakan waktu puluhan hingga ratusan milidetik, berisiko mengganggu pembacaan sensor periodik jika tidak dipisahkan arsitekturnya.
3. **Sulitnya Mencari Insiden:** Pengguna harus menyaring berkas berukuran besar untuk menemukan satu momen benturan atau guncangan.

## 2. Solusi: *Event-Based Recording*

**Embedded Event Black Box** bekerja seperti kotak hitam (*flight data recorder*) sederhana:
1. **Akuisisi Kontinu ke RAM (*Planned in Core*):** Kedua IMU (MPU6050 I2C dan ADXL345 SPI) dibaca pada 100 Hz dan disimpan ke *rolling ring buffer* di RAM (tidak menyentuh microSD).
2. **Deteksi Pemicu (*Trigger*):** Ketika magnitudo guncangan melampaui ambang batas, jendela sampel **5 detik sebelum kejadian (*pre-event*)** dan **5 detik sesudah kejadian (*post-event*)** dibekukan.
3. **Persistensi Atomik & Integritas (`blackbox_storage`):** Paket event ditulis ke microSD melalui mekanisme dua tahap `E<7-hex>.TMP` → `fsync()` → `rename()` ke `.CSV`, lengkap dengan header metadata dan checksum **IEEE 802.3 CRC-32**.
4. **Pemantauan & Unduhan (`blackbox_interface`):** Pengguna dapat memantau status lewat LED / opsional OLED SSD1306 serta mengunduh daftar dan isi berkas `.CSV` melalui Wi-Fi SoftAP + HTTP Server.

## 3. Ruang Lingkup & Batasan Jujur

- **Prototipe Akademik:** Proyek ini ditujukan untuk pembelajaran mata kuliah **Sistem Tertanam (UNPAD)**, **bukan** perekam kecelakaan kendaraan komersial atau tersertifikasi keselamatan (*safety-certified*).
- **Baseline Aktif:** Arsitektur **Motion Event Black Box** (5 modul ESP-IDF). Proposal alternatif *DC Power Glitch Blackbox* masih berstatus usulan (*pending*).
- **Status Fisik:** Seluruh komponen yang ada saat ini baru diverifikasi melalui *host test* (dengan stub/mock), cross-compile, dan link ELF ESP-IDF `v5.4.4`; belum ada uji pada perangkat keras fisik ESP32-S3 (`UNVERIFIED ON HARDWARE`).
