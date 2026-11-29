# Kebutuhan Akademik & Tujuan Pembelajaran

## 1. Pemisahan Sumber Kebutuhan (Faktual vs Brief Internal)

Sesuai audit pada `docs/00-PETA-KONTEKS.md`, kebutuhan proyek dibedakan secara tegas menjadi dua sumber agar tidak ada klaim berlebih:

1. **Acuan Materi Kuliah (`tugas sister.pptx`, 5 slide):**
   - Menampilkan blok sistem berbasis **ESP32-S3** dengan **display**, sensor **I2C**, sensor **SPI**, **SD card**, **SoftAP**, dan **scheduler (FreeRTOS)**.
   - Menekankan mahasiswa mempelajari library/driver resmi, menyederhanakan (*reduce*) kode menjadi berkas `.h` dan `.c`/`.cpp` yang terstruktur, serta memanfaatkan task/semaphore FreeRTOS dan contoh Wi-Fi.
2. **Rancangan Internal Kelompok (Bukan Mandat Tertulis Slide Dosen):**
   - Spesifikasi *Motion Event Black Box*: laju sampling 100 Hz, jendela 5 detik *pre-event* + 5 detik *post-event*, pembagian tepat 5 modul, target waktu 3 minggu, dan estimasi anggaran Rp300.000 berasal dari **kesepakatan internal kelompok**.

> **Aturan Integritas Akademik:** Saat menyusun laporan atau presentasi, jangan menyebut spesifikasi internal kelompok seolah-olah merupakan syarat tertulis resmi dari dosen kecuali dosen mengonfirmasinya.

## 2. Tujuan Pembelajaran Rekayasa

Melalui proyek ini, setiap anggota tim diharapkan menguasai:
- Pemisahan antarmuka publik (`.h`) dan implementasi (`.c`) dalam bahasa **Embedded C** pada **ESP-IDF v5.4.4**.
- Pengelolaan periferal **SPI** (microSD, ADXL345) dan **I2C** (MPU6050, opsional OLED SSD1306).
- Penyimpanan aman di **FATFS/VFS** dengan proteksi *partial write* (`.TMP` â†’ `.CSV`) dan deteksi korupsi data (**CRC-32**).
- Sinkronisasi tugas **FreeRTOS** (task, queue, mutex, atomic status) agar I/O lambat tidak memblokir akuisisi real-time.
- Pengujian bertingkat (*host unit/fault test* vs *firmware build* vs *hardware bring-up*).
