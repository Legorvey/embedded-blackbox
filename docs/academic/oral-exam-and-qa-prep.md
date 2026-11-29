# Persiapan Tanya-Jawab & Ujian Lisan (*Oral Exam Prep*)

## 10 Pertanyaan Teknis yang Sering Ditanyakan Penguji

1. **Mengapa memakai perekaman berbasis event, bukan menulis terus-menerus ke microSD?**  
   *Kunci:* Menghemat ruang microSD, mengurangi keausan sel NAND flash, dan menghindari latensi tulis SD mengganggu sampling 100 Hz.
2. **Mengapa `blackbox_storage` menulis ke `.TMP` lalu `rename()` ke `.CSV`?**  
   *Kunci:* Mencegah `blackbox_interface` mengunduh file setengah jadi, setelah `fflush()` dan `fsync()` memastikan data masuk ke kartu.
3. **Apakah `rename()` di FAT32 menjamin 100% aman dari mati listrik?**  
   *Kunci:* Tidak 100% pada level tabel cluster FAT32; namun ini mencegah pembaca melihat berkas parsial pada kondisi normal.
4. **Mengapa menyimpan akselerasi dalam `int32_t mg` dan bukan `float g`?**  
   *Kunci:* Deterministik, bebas bug format `NaN`/`Inf`, dan CRC-32 konsisten antara PC dan ESP32-S3.
5. **Mengapa `bb_storage_compute_samples_crc32()` memproses field satu per satu secara *little-endian*?**  
   *Kunci:* Menghindari perbedaan *struct padding* antar-compiler.
6. **Mengapa `SPI2_HOST` (microSD) dan `SPI3_HOST` (ADXL345) disarankan dipisah?**  
   *Kunci:* Perbedaan SPI Mode 0 vs Mode 3 dan mencegah *busy-wait* `sdspi_host` mengganggu sampling 100 Hz.
7. **Mengapa `bb_storage_get_status()` memakai `__atomic_load_n` dan HTTP memakai *reader lease*?**  
   *Kunci:* Agar UI dan penulisan event tidak saling memblokir ketika transfer Wi-Fi atau tulis SD lambat.
8. **Mengapa `CONFIG_FREERTOS_HZ=1000` dibutuhkan?**  
   *Kunci:* Resolusi tick 1 ms diperlukan agar `vTaskDelayUntil()` 10 ms (100 Hz) presisi.
9. **Apa batas *host test* dibanding pengujian hardware fisik?**  
   *Kunci:* Host test memakai stub/mock sehingga memverifikasi logika C dan parser, bukan wiring listrik `3.3V`, sinyal SPI/I2C, atau brownout Wi-Fi.
10. **Mengapa `format_if_mount_failed` dipaksa `false`?**  
    *Kunci:* Mencegah data event lama di kartu SD terhapus otomatis akibat gangguan kontak sesaat.
