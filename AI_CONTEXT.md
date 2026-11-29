# AI_CONTEXT.md — Konteks Teknis Proyek Menyeluruh (Model-Agnostic)

> **Cakupan Dokumen:** Seluruh proyek **Embedded Event Black Box** (5 modul tim, repositori Git tunggal di akar `Black Box/`, 13 domain `docs/`).  
> **Tujuan:** Memberikan konteks akurat dan netral-model kepada asisten AI mana pun tanpa memerlukan riwayat percakapan sebelumnya.

---

## 1. Hierarki Sumber Kebenaran (*Source of Truth*)

Jika terjadi perbedaan antar-dokumen, ikuti urutan otoritas berikut (tertinggi ke terendah):

1. **Kode Sumber & Header C Aktual (Ter-track di Repositori):**
   - Storage kanonis: `components/blackbox_storage/include/blackbox_storage.h` & `components/blackbox_storage/blackbox_storage.c`
   - Entrypoint starter: `main/main.c`
   - Konfigurasi proyek: `CMakeLists.txt`, `sdkconfig.defaults`
2. **Workbench Lokal (*Git-Ignored*, Belum Dipublikasikan ke Git):**
   - IMU hardened (lokal): `imu_integration_workbench/` (`blackbox_imu_spi`, `blackbox_imu_i2c`; kiriman asli di `blackbox_imu_sensors/`)
   - Interface & OLED hardened (lokal): `interface_integration_workbench/` (`blackbox_interface`, `bb_oled_ssd1306`; kiriman asli PlatformIO di `blackbox_interface/`)
3. **Suite Uji & Log Bukti Terukur:**
   - Storage (tracked): `tests/test_blackbox_storage_host.c`, `evidence/phase11-reader-lease-host-test-log.txt` (`9/9` host test PASS), `evidence/build-and-test-log.txt` (build historis `205,056` B)
   - IMU workbench (lokal): `9/9` *mocked* host test PASS, ELF link ESP-IDF `v5.4.4` PASS
   - Interface workbench (lokal): `16/16` *mocked* host test PASS, build gabungan `920,076` B
4. **Dokumen Kontrak & Inventaris:**
   - `AGENTS.md`, `TEAM_MODULES.md`, `TEAM_HANDOFF.md`, `docs/architecture/data-contracts.md`, `docs/verification/verification-status.md`
5. **Proposal Internal (Lokal Only, Git-Ignored):**
   - Usulan alternatif *DC Power Glitch Blackbox* berstatus **pending / tidak disetujui** dan dikecualikan dari repositori publik.

---

## 2. Matriks Ketersediaan Modul & Kepemilikan Tim

| Modul | Pemilik / Provenance | Lokasi Sumber Terbaru | Status Kode | Verifikasi Terukur |
|---|---|---|---|---|
| `blackbox_storage` | **Aditya** (Terkonfirmasi) | `components/blackbox_storage/` (tracked) | `IMPLEMENTED` (header publik + test hooks) | `9/9` host test PASS (GCC 4.9.2 & MATLAB lcc64), cross-compile `162,760` B `0 warnings`, historical full build `205,056` B |
| `blackbox_imu_spi` (ADXL345) | **Abraham** (pembagian dg **Dzikra** *pending*) | `imu_integration_workbench/` (*local-only, git-ignored*) | `HARDENED (Workbench)` (4 fungsi publik) | `9/9` *mocked* host test PASS, ELF link ESP-IDF `v5.4.4` PASS |
| `blackbox_imu_i2c` (MPU6050) | **Abraham** (pembagian dg **Dzikra** *pending*) | `imu_integration_workbench/` (*local-only, git-ignored*) | `HARDENED (Workbench)` (4 fungsi publik) | `9/9` *mocked* host test PASS, ELF link ESP-IDF `v5.4.4` PASS |
| `blackbox_interface` | **Fakih** (Terkonfirmasi) | `interface_integration_workbench/` (*local-only, git-ignored*) | `HARDENED (Workbench)` (9 fungsi publik + HTTP chunked + Kconfig) | `16/16` *mocked* host test PASS, build gabungan `920,076` B |
| `bb_oled_ssd1306` | Tambahan Phase 10 (kandidat opsional) | `interface_integration_workbench/` (*local-only, git-ignored*) | `OPTIONAL / DISABLED BY DEFAULT` (7 fungsi publik) | Tercakup di `16/16` *mocked* host test & build gabungan |
| `blackbox_core` | **Trialdy** (Terkonfirmasi, kode belum ada) | *Belum ada direktori* | `PLANNED / NOT IMPLEMENTED` | Tidak ada |

> **Peringatan Kritis:** Salinan `blackbox_storage` lama di `blackbox_imu_sensors/components/blackbox_storage/` adalah salinan usang dan **dilarang** dipakai. Selalu gunakan `components/blackbox_storage/`.

---

## 3. Ringkasan Kontrak Teknis Kritis

- **Target & Framework:** `esp32s3`, **ESP-IDF v5.4.4**, bahasa **C**, `CONFIG_FREERTOS_HZ=1000`, `CONFIG_FATFS_FS_LOCK=16`, `CONFIG_ESP_MAIN_TASK_STACK_SIZE=6144`.
- **Satuan Sensor Seragam:** Akselerasi `int32_t` dalam **milli-g (`mg`)**; kecepatan sudut `int32_t` dalam **milli-deg/s (`mdps`)**; timestamp `esp_timer_get_time()` dalam **mikrodetik (`us`)**.
- **Storage Engine (`components/blackbox_storage/`):**
  - `format_if_mount_failed` wajib `false`.
  - Penulisan dua tahap: `E<7-hex>.TMP` → header `# ` + kolom + sampel + footer `# END_EVENT,count=<N>,crc32=0x<8-HEX>` → `fflush` → `fsync` → `fclose` → `rename` ke `.CSV`.
  - `BB_STORAGE_MAX_SAMPLES = 2048U` (cukup untuk 2 sensor × 100 Hz × 10 s = `2,000` sampel + margin 48).
  - *Reader lease* (`bb_storage_open_completed_event`, `bb_storage_read_event_chunk`, `bb_storage_close_event_reader`) memegang slot reader di luar mutex utama agar HTTP download lambat tidak memblokir `bb_storage_write_event()` dan `bb_storage_deinit()` menolak unmount bila `active_readers > 0`.
- **Bus & Pinout:**
  - Semua pin hardware fisik masih `TBD` / `UNVERIFIED ON HARDWARE`.
  - Rekomendasi arsitektur: `SPI2_HOST` untuk microSD (`SDSPI_DEFAULT_HOST`), `SPI3_HOST` untuk ADXL345 (`max_transfer_sz = 64`, Mode 3), `I2C_NUM_0` (`driver/i2c_master.h`) untuk MPU6050 (`0x68`) dan opsional OLED SSD1306 (`0x3C`) melalui `existing_bus`.

---

## 4. Batas Repositori Publik vs Lokal

- **Repositori Git (`Black Box/`):** Seluruh file yang ter-track Git harus **100% mandiri (*self-contained*)**. Tidak boleh ada link keluar repo (`../`), tidak boleh menyertakan kode kontributor tanpa izin publikasi tertulis & lisensi, dan tidak boleh menyertakan proposal internal privat atau path absolut mesin lokal.
- **Direktori Lokal (*Git-Ignored*):** `blackbox_imu_sensors/`, `blackbox_interface/`, `imu_integration_workbench/`, `interface_integration_workbench/`, arsip `.zip`, dan proposal internal tetap aman di lokal tanpa masuk ke indeks Git atau GitHub Download ZIP.
