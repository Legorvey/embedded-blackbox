# Implementasi Internal, Skema CSV v1 & CRC-32

## 1. Validasi Konfigurasi & Mount SDSPI

- `BB_STORAGE_CONFIG_DEFAULT()` menetapkan `mount_point = "/sdcard"`, `host_id = SDSPI_DEFAULT_HOST` (`SPI2_HOST`), seluruh pin `GPIO_NUM_NC` (`-1`), `manage_spi_bus = true`, `format_if_mount_failed = false`, `max_open_files = 4`, `max_freq_khz = 20000`.
- `bb_storage_init()` menolak `SPI1_HOST` (flash internal), pin invalid ESP32-S3 (`is_valid_esp32s3_gpio()`), pin duplikat, `format_if_mount_failed == true`, dan `mount_point` lebih dari 13 karakter pada target ESP-IDF (`ESP_VFS_PATH_MAX - 2`).

## 2. Alur Penulisan Dua Tahap (`.TMP` → `.CSV`)

1. Bangun path 8.3 FAT: `E<7-hex>.TMP` dan `E<7-hex>.CSV` untuk `event_id` (`1..0x0FFFFFFF`).
2. Jika file `.CSV` target sudah ada, kembalikan `ESP_ERR_INVALID_STATE` (tidak pernah menimpa event lama).
3. Hapus `.TMP` basi jika ada, lalu `fopen(.TMP, "wb")`.
4. Tulis 8 baris header komentar `# `, baris header 10 kolom, seluruh baris sampel (`mg`, `mdps`), dan footer `# END_EVENT,count=<N>,crc32=0x<8-HEX>`.
5. Panggil `fflush()` + `fsync(fileno(fp))` + `fclose()`, lalu `rename(.TMP, .CSV)`.
6. Jika gagal di langkah mana pun, hapus `.TMP`; `errno == ENOSPC` dipetakan ke `ESP_ERR_NO_MEM` (`BB_STORAGE_STATUS_FULL`).

## 3. Verifikasi & CRC-32

- `bb_storage_compute_samples_crc32()` menghitung **IEEE 802.3 CRC-32** (`0xEDB88320`) atas representasi biner *little-endian* ke-9 field setiap `bb_storage_sample_t` (37 byte/sampel).
- `bb_storage_verify_event_file()` memakai parser baris ketat (tanpa `sscanf`) untuk memverifikasi header, jumlah sampel, setiap nilai integer, dan kecocokan CRC-32 footer.
