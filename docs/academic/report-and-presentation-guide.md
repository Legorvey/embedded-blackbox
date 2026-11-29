# Kerangka Laporan, Panduan Presentasi & Rencana Demo

## 1. Kerangka Laporan Teknis yang Disarankan

1. **Pendahuluan & Latar Belakang:** Keterbatasan multimeter/logger lambat terhadap *voltage sag* `5–100 ms` dan keunggulan *event-based recording* (`1.0 s` *pre-event* + `2.0 s` *post-event*).
2. **Arsitektur Sistem & Desain Kelistrikan:** Diagram blok 5 tanggung jawab (`Core`, `MCP3008 SPI`, `INA219 I2C`, `Storage`, `Interface/OLED`), suplai perekam independen + *shared GND*, AFE `10:49`, pemisahan `SPI2`/`SPI3`, & penjadwalan dual-core FreeRTOS.
3. **Implementasi per Modul (Jujur sesuai status):**
   - `blackbox_storage` (`.TMP`→`.CSV`, CRC-32, mutex statis, *reader-lease* — terimplementasi pada `CSV v1`, siap adaptasi `CSV v2`).
   - `blackbox_interface` & `bb_oled_ssd1306` (SoftAP, HTTP chunked — terverifikasi di workbench, perlu adaptasi telemetri Power).
   - `blackbox_adc_spi`, `blackbox_power_i2c`, & `blackbox_core` (kontrak rancangan jika masih `PLANNED`, atau implementasi aktual setelah Phase 12B/12C).
4. **Verifikasi & Pembahasan:** Pisahkan tegas hasil **host/mock test** (`9/9` Storage, `16/16` Interface workbench), **build ESP-IDF v5.4.4** (`205,056` B / `920,076` B), dan **status hardware fisik** (`UNVERIFIED ON HARDWARE` sebelum uji fisik).

## 2. Rencana Demo (Hanya Setelah Gerbang Keselamatan Terpenuhi)

1. Verifikasi catu daya perekam independen & koneksi SoftAP `BlackBox_ESP32S3` (`192.168.4.1`).
2. Picu *voltage sag* aman pada beban uji 12V (resistor $\ge 25\text{ W}$ / *current-limit*) → tunjukkan perubahan state `ARMED → TRIGGERED → COMMIT` pada OLED/HTTP.
3. Unduh berkas `E*.CSV` lewat portal HTTP dan plot kurva `rail_mv` (500 Hz) + `current_ma` (10 Hz) serta verifikasi footer CRC-32.
