# Sistem Berkas FATFS & VFS di ESP-IDF

## 1. Konsep Dasar & Mekanisme Teknis
- **FATFS** adalah pustaka sistem berkas FAT16/FAT32 ringan untuk sistem tertanam.
- **VFS (*Virtual File System*)** di ESP-IDF menjembatani fungsi standar C (`fopen`, `fread`, `fprintf`, `fflush`, `fsync`, `rename`, `unlink`) ke driver FATFS yang terpasang di *mount point* seperti `"/sdcard"`.

## 2. Relevansi Langsung dengan Black Box
- `sdkconfig.defaults` menyetel `CONFIG_FATFS_FS_LOCK=16`, `CONFIG_FATFS_LFN_HEAP=y`, `CONFIG_FATFS_MAX_LFN=64`.
- Nama berkas mengikuti format 8.3 FAT (`E0000001.TMP` → `E0000001.CSV`).
- **Aturan Kritis `vfs_fat.c`:** Memanggil `opendir()`/`stat()` langsung di `/sdcard` saat writer aktif berisiko memicu konflik; gunakan `bb_storage_list_completed_events()` dan *reader lease* (`bb_storage_open_completed_event`).
- **Batas Panjang Path:** Pada ESP-IDF v5.4.4, `mount_point` dibatasi `<= 13` karakter (`ESP_VFS_PATH_MAX - 2`).

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mengira `rename()` di FAT32 100% kebal mati listrik pada level tabel cluster. `fsync()` + `rename()` mencegah pembaca melihat file parsial, tetapi hilangnya daya tepat saat update FAT tetap berisiko.
- **Trade-off:** Format nama 8.3 (`E<7-hex>.CSV`) membatasi panjang nama file, namun sangat kompatibel dan minim alokasi LFN (*Long File Name*).

## 4. Latihan Pemahaman
1. Apa peran VFS sehingga `blackbox_storage.c` bisa memakai `fopen()` standar C?
2. Mengapa `blackbox_interface` dilarang memanggil `opendir("/sdcard")` langsung saat writer aktif?

**Bacaan Terkait:** [`microsd.md`](./microsd.md) · [`../modules/storage/implementation-and-csv-crc32.md`](../modules/storage/implementation-and-csv-crc32.md)
