# Topologi Bus, Anggaran Memori & Kepemilikan Sumber Daya

> **Status:** Topologi yang direkomendasikan untuk **DC Power Glitch Blackbox** (berbasis SRS + audit arsitektur). Seluruh pemetaan pin fisik masih **`TBD` / `UNVERIFIED ON HARDWARE`**.

---

## 1. Topologi Bus SPI & I2C

| Bus | Perangkat | Mode / Kecepatan | Kepemilikan & Arbitrasi | Catatan Teknis |
|---|---|---|---|---|
| **`SPI2_HOST`** (`SDSPI_DEFAULT_HOST`) | microSD Card (FAT32) | SPI Mode 0, maks `20 MHz` (`4–10 MHz` untuk breadboard) | `blackbox_storage` (`manage_spi_bus = true`) | Memerlukan `SPI_DMA_CH_AUTO` & `max_transfer_sz >= 4000`. Jangan pakai `SPI1_HOST` (Flash internal). |
| **`SPI3_HOST`** | **MCP3008** (10-bit SAR ADC) | SPI Mode 0/1 (`0,0`), **$\le 1\text{ MHz}$** pada 3.3V | `blackbox_adc_spi` (`manage_spi_bus = true`) | Terpisah fisik dari `SPI2_HOST` agar *erase stall* microSD ($50\text{--}250\text{ ms}$) tidak memblokir sampling 500 Hz. Transaksi 3 byte $\approx 24\ \mu\text{s}$. |
| **`I2C_NUM_0`** | **INA219** (`0x40`) + **SSD1306 OLED** (`0x3C`) | `100–400 kHz` (`driver/i2c_master.h`) | Satu pemilik bus (`i2c_master_bus_handle_t`); perangkat kedua memakai `existing_bus` + **Mutex I2C** | Mutex FreeRTOS dengan *priority inheritance* & timeout $\le 20\text{ ms}$. Dilarang mencampur `driver/i2c.h` lama. |

> **Pertanyaan Terbuka (Brief Dosen):** Perlu konfirmasi apakah persyaratan tugas mewajibkan *dua perangkat per protokol* atau *dua bus terpisah per protokol*. Desain saat ini menempatkan 2 perangkat SPI pada 2 host (`SPI2` + `SPI3`) demi isolasi deterministik 500 Hz, dan 2 perangkat I2C pada 1 bus (`I2C_NUM_0`).

---

## 2. Aturan Kritis `vfs_fat.c` & `max_open_files`

- Di ESP-IDF `v5.4.4`, memanggil `opendir()` atau `stat()` langsung pada `/sdcard` ketika `bb_storage_write_event()` aktif berisiko memicu kondisi balap (*race condition*) pada FATFS VFS.
- **Aturan Wajib:** `blackbox_interface` harus memakai `bb_storage_list_completed_events()` dan API **reader-lease** (`bb_storage_open_completed_event` + `bb_storage_read_event_chunk` + `bb_storage_close_event_reader`).
- `max_concurrent_downloads` (`1..3`) harus selalu `<= storage.max_open_files - 1` (default Storage `max_open_files = 4`, sehingga selalu tersisa minimal 1 slot untuk writer).

---

## 3. Anggaran Memori & Partisi Flash

| Sumber Daya | Ukuran Terukur / Estimasi | Catatan Rekayasa |
|---|---|---|
| **Storage-only Starter (`embedded_blackbox.bin`)** | `205,056` B (~200 KiB) | Terukur pada clean build ESP-IDF `v5.4.4` (`2026-11-29`). |
| **Build Gabungan Workbench Sebelumnya** | `920,076` B (~898 KiB) | Referensi historis (Storage + IMU + SoftAP/HTTP + OLED) sebelum `blackbox_core` & driver daya baru. |
| **Partisi Aplikasi (`partitions.csv`)** | **$\ge 1.5\text{--}2.0\text{ MB}$** (`>= 4 MB` Flash) | Partisi bawaan `Single factory app` 1 MB tidak mencukupi untuk Wi-Fi SoftAP + HTTP + FATFS + Core. |
| **Buffer Sampel Power (SRAM Statis)** | `~48,000` B (~46.9 KiB) | `1500` sampel × `16 B` (`bb_power_sample_t`) × 2 buffer (*ring* + *snapshot*). |
| **HTTP Streaming Buffer** | `1,024` B per chunk | Menghindari alokasi buffer besar (file CSV 1500 baris $\approx 60\text{--}80\text{ KiB}$). |
| **Stack Task Utama / Writer** | Writer $\ge 6,144$ B; UI `4,096` B; HTTP `6,144` B | Wajib diverifikasi dengan `uxTaskGetStackHighWaterMark()` ($\ge 25\%$ headroom). |
