# Kartu microSD & Antarmuka SDSPI

## 1. Konsep Dasar & Mekanisme Teknis
Kartu **microSD** berisi memori NAND Flash dan pengontrol internal (*FTL — Flash Translation Layer*). Pada mikrokontroler tanpa pin SDIO khusus, kartu microSD diakses melalui mode **SPI (SDSPI)** menggunakan CMD/response SPI Mode 0. Operasi tulis ke flash terjadi per blok/halaman dan memiliki latensi tidak seragam (*garbage collection* internal SD card bisa memakan puluhan hingga ratusan ms).

## 2. Relevansi Langsung dengan Black Box
- `blackbox_storage` memakai `esp_vfs_fat_sdspi_mount()` di atas `SPI2_HOST` (`SDSPI_DEFAULT_HOST`).
- `format_if_mount_failed` **wajib `false`** agar kartu SD tidak terformat otomatis jika terjadi gangguan kontak sesaat.
- Karena penulisan SD card lambat dan tidak deterministik, `bb_storage_write_event()` hanya boleh dipanggil dari *writer task*, bukan dari loop sampling 100 Hz.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Menulis satu baris CSV lalu `fopen`/`fclose` setiap 10 ms (sangat lambat dan merusak flash), atau mencabut kartu SD saat `active_readers > 0`.
- **Trade-off:** Menulis seluruh event sekaligus dalam satu sesi `fopen(.TMP)` → `fsync()` → `rename(.CSV)` meminimalkan keausan flash dan latensi rata-rata.

## 4. Latihan Pemahaman
1. Mengapa `format_if_mount_failed` dilarang bernilai `true`?
2. Mengapa latensi penulisan microSD tidak konstan?

**Bacaan Terkait:** [`fatfs-and-vfs.md`](./fatfs-and-vfs.md) · [`../modules/storage/README.md`](../modules/storage/README.md)
