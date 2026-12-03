<div align="center">

# Panduan Serah Terima untuk Tim

### DC Power Glitch Blackbox — Komponen Kanonis `blackbox_storage`

**ESP32-S3 · ESP-IDF v5.4.4 · SDSPI · FATFS/VFS · CRC-32 · Reader-Lease**

*Mulai dari sini jika kamu anggota kelompok yang ingin mengintegrasikan `blackbox_storage` ke firmware utama.*

</div>

> **Diperbarui Phase 12A (Baseline DC Power Glitch Blackbox).**  
> Komponen `components/blackbox_storage/` saat ini terimplementasi dan terverifikasi host untuk skema **`CSV v1`** (Motion `mg`/`mdps`) dengan seluruh mesin atomik `.TMP` → `.CSV`, CRC-32, dan *reader-lease* siap pakai. Adaptasi ke skema **`CSV v2` Power** (`bb_power_sample_t`) dijadwalkan pada Phase 12B.

---

## 1. Status Singkat `blackbox_storage`

- **Yang Sudah Selesai & Terverifikasi (`CSV v1` Baseline):**
  - Mount & lifecycle SPI aman (`SPI2_HOST`/`SPI3_HOST`, `format_if_mount_failed = false`, rollback `spi_bus_free()`).
  - Penulisan dua tahap `E<7-hex>.TMP` → `fflush()` + `fsync()` + `fclose()` → `rename()` ke `.CSV`, IEEE 802.3 CRC-32, parser ketat, self-test `BBTEST00`, mutex statis, status atomik *lock-free*, dan 5 API **reader-lease** (Phase 11).
  - Terverifikasi **`9/9 PASS`** host test ([`tests/run_tests.ps1`](tests/run_tests.ps1)), cross-compile `162,760` B (`0 warnings`), dan clean build ESP-IDF `v5.4.4` (`205,056` B, [`evidence/build-and-test-log.txt`](evidence/build-and-test-log.txt)).
- **Status Hardware Fisik:** **`UNVERIFIED ON HARDWARE`** (starter [`main/main.c`](main/main.c) menyetel pin `GPIO_NUM_NC` agar aman keluar dini).
- **Adaptasi Phase 12B (Belum Diimplementasikan):** Menambahkan varian skema **`CSV v2` Power (`BB_STORAGE_FORMAT_VERSION_POWER = 2U`)** untuk `bb_power_sample_t` (`rail_mv`, `bus_mv`, `current_ma`, `power_mw`) tanpa merusak kompatibilitas `CSV v1`.

---

## 2. Syarat Integrasi untuk Tim

- **`blackbox_core` (Trialdy):** Panggil `bb_storage_write_event()` hanya dari **Writer Task** (Core 0, stack $\ge 6144\text{ B}$) melalui Queue. Jangan memanggil dari loop akuisisi 500 Hz di Core 1. Pastikan `event_id` unik antar-reboot.
- **`blackbox_adc_spi` (PIC `TBD`):** Gunakan **`SPI3_HOST`** terpisah untuk MCP3008 agar *erase stall* microSD (`50–250 ms`) di **`SPI2_HOST`** tidak mengganggu sampling 500 Hz.
- **`blackbox_interface` (Fakih):** Gunakan `bb_storage_get_status()` (*lock-free*), `bb_storage_list_completed_events()`, `bb_storage_is_completed_event_filename()`, dan **reader-lease APIs** (`bb_storage_open_completed_event()`, `bb_storage_read_event_chunk()`, `bb_storage_close_event_reader()`) untuk unduhan HTTP aman (`<= max_open_files - 1` stream).

---

## 3. Peta Bacaan Lanjutan

| Topik | Dokumen |
|---|---|
| Audit SRS & Keselamatan 12V | [`docs/architecture/requirements-and-audit.md`](docs/architecture/requirements-and-audit.md) |
| Kontrak Data `CSV v2` vs `v1` | [`docs/architecture/data-contracts.md`](docs/architecture/data-contracts.md) |
| API Reference Storage | [`docs/modules/storage/api-reference.md`](docs/modules/storage/api-reference.md) |
| Checklist Bring-Up Hardware | [`docs/hardware/hardware-bringup.md`](docs/hardware/hardware-bringup.md) |
| Status Verifikasi Jujur | [`docs/verification/verification-status.md`](docs/verification/verification-status.md) |
