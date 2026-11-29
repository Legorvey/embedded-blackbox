# Topologi Bus, Anggaran Memori & Kepemilikan Sumber Daya

## 1. Topologi Bus SPI & I2C (Rekomendasi Arsitektur)

| Bus | Perangkat | Mode / Kecepatan | Kepemilikan | Catatan Penting |
|---|---|---|---|---|
| **`SPI2_HOST`** (`SDSPI_DEFAULT_HOST`) | microSD Card | SPI Mode 0, maks `20 MHz` | `blackbox_storage` (`manage_spi_bus = true`) | Memerlukan `SPI_DMA_CH_AUTO` dan `max_transfer_sz >= 4000`. Jangan pakai `SPI1_HOST` (flash internal!). |
| **`SPI3_HOST`** *(Usulan pemisahan)* | ADXL345 (`blackbox_imu_spi`) | SPI Mode 3, `2 MHz` (`100 kHz..5 MHz`) | `blackbox_imu_spi` (`manage_spi_bus = true`) | Dipisah dari `SPI2_HOST` agar *busy-wait* microSD tidak mengganggu sampling 100 Hz dan tidak bentrok Mode 0 vs Mode 3. |
| **`I2C_NUM_0`** | MPU6050 (`0x68`) + opsional OLED SSD1306 (`0x3C`) | `400 kHz` (`driver/i2c_master.h`) | Satu pemilik membuat bus; perangkat kedua memakai `manage_i2c_bus = false` + `existing_bus` | Dilarang mencampur driver warisan `driver/i2c.h` dengan `driver/i2c_master.h`. |

## 2. Aturan Kritis `vfs_fat.c` & `max_open_files`

- Di ESP-IDF `v5.4.4`, memanggil `opendir()` atau `stat()` langsung pada `/sdcard` ketika `bb_storage_write_event()` aktif berisiko memicu kondisi balap (*race condition*) pada FATFS VFS.
- **Aturan Wajib:** `blackbox_interface` harus memakai `bb_storage_list_completed_events()` dan API *reader lease* (`bb_storage_open_completed_event` + `read_event_chunk` + `close_event_reader`).
- `max_concurrent_downloads` pada Interface (`1..3`) harus selalu `<= storage.max_open_files - 1` (default Storage `max_open_files = 4`, sehingga selalu tersisa minimal 1 slot untuk writer).

## 3. Anggaran Memori & Partisi Flash (`docs/12`)

- **Ukuran Build Terukur:**
  - Storage-only starter: `205,056` B (`embedded_blackbox.bin`, log `2026-11-14`).
  - Build gabungan workbench Phase 10 (Storage + IMU + Interface + OLED): **`920,076` B** (~898 KiB).
- **Implikasi Partisi:** Partisi bawaan `Single factory app` (`1 MiB = 1,048,576 B`) hanya menyisakan ~128 KiB sebelum ditambah `blackbox_core`. Untuk integrasi final, diperlukan flash `>= 4 MiB` dengan partisi `factory` **`>= 2 MiB`**.
- **Anggaran RAM Sampel:** `2048` sampel × `sizeof(bb_storage_sample_t)` (~40–48 B termasuk padding) ≈ **~96 KiB** per snapshot buffer penuh (jika 100 Hz × 2 sensor × 10 s = 2000 sampel). Ukuran berkas CSV penuh ≈ `120 KiB`, sehingga HTTP *streaming* menggunakan buffer `1024 B` agar tidak membebani heap/DIRAM.
