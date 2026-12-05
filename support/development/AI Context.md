# AI_CONTEXT.md â€” Konteks Teknis Proyek Menyeluruh (Model-Agnostic)

> **Cakupan Dokumen:** Seluruh proyek **ESP32-S3 Motion Event Black Box** (repositori Git tunggal di akar `Black Box/`, branch aktif `feat/monorepo`).  
> **Tujuan:** Memberikan konteks akurat dan netral-model kepada asisten AI mana pun tanpa memerlukan riwayat percakapan sebelumnya.

---

## 1. Hierarki Sumber Kebenaran (*Source of Truth*)

Jika terjadi perbedaan antar-dokumen, ikuti urutan otoritas berikut (tertinggi ke terendah):

1. **Kode Sumber & Header C Aktual (Ter-track di Repositori):**
   - Core & LwRB: `components/blackbox_core/` (Trialdy `7b51c38` + LwRB MIT)
   - Storage kanonis: `components/blackbox_storage/` (Aditya, `e8e99b2` tidak diubah)
   - IMU SPI (BMI160 primary + ADXL345 legacy): `components/blackbox_imu_spi/` (`bb_bmi160_spi.c/.h` + Abraham's hardened ADXL345)
   - IMU I2C (MPU6050): `components/blackbox_imu_i2c/` (Dzikra / Abraham, hardened)
   - Interface & OLED (128x32 on I2C1): `components/blackbox_interface/` (Fakih, hardened + `bb_interface_set_led_gpio()` adapter)
   - Orkestrasi utama: `main/main.c`, `main/app_tasks.h`, `main/app_mpu_task.c`, `main/app_bmi_task.c`, `main/app_storage_task.c`, `main/board_config.h`, `CMakeLists.txt`, `partitions.csv`, `sdkconfig.defaults` (16 MB Flash, 8 MB Octal PSRAM @ 80 MHz, `EXT_RAM_BSS_ATTR`; 5s+5s nominal / `2001`-record capacity, `500+500` single-IMU; CSV IDs: `MPU6050=1`, `BMI160=2`, historis `ADXL345=2`/`BMI160=3`; v474 SD on SPI2; `test_sd/` & `test_hw/` standalone).
2. **Catatan Sinkronisasi Upstream:**
   - `UPSTREAM_SYNC.md` (provenance `trialdy/main` SHA `7b51c3857a89079f9fefc0751bccc0f972038fef`, modul Phase 15 yang dihapus, dan prosedur sinkronisasi)
   - `prompts/upstream_sync.md` (prompt sinkronisasi ulang)
3. **Suite Uji & Log Bukti Terukur:**
   - Storage: `tests/test_blackbox_storage_host.c` (**9/9 PASS**)
   - Core & LwRB: `components/blackbox_core/tests/test_core.c` & `test_lwrb.c` (**PASS**)
   - IMU mocked: `imu_integration_workbench/tests/run_imu_tests.ps1` (**9/9 PASS**)
   - Interface, OLED & Lease mocked: `interface_integration_workbench/tests/run_interface_tests.ps1` (**16/16 PASS**)
   - ESP-IDF v5.4.4 builds (`build_safe` dan `build_enabled` dengan `BB_BUILD_TEST_ENABLE_ALL=1`)
4. **Arsip Historis (Non-Aktif):**
   - **DC Power Glitch Blackbox** diarsipkan sebagai alternatif historis; materi rekayasa dan pembelajarannya tetap dipertahankan untuk referensi.

---

## 2. Matriks Modul & Kepemilikan Tim (Kanonial)

| Modul | Pemilik / Provenance | Lokasi Kanonis | Status | Verifikasi |
|---|---|---|---|---|
| `blackbox_core` | **Trialdy** (`trialdy/main` `7b51c38`) | `components/blackbox_core/` | `CANONICAL` | `test_core.c` + `test_lwrb.c` PASS |
| `blackbox_storage` | **Aditya** (`e8e99b2`) | `components/blackbox_storage/` | `CANONICAL` | `9/9` host test PASS |
| `blackbox_imu_spi` | **Abraham** *(batas kepenulisan pending)* | `components/blackbox_imu_spi/` | `CANONICAL` | `9/9` IMU mocked test PASS |
| `blackbox_imu_i2c` | **Dzikra** / **Abraham** | `components/blackbox_imu_i2c/` | `CANONICAL` | `9/9` IMU mocked test PASS |
| `blackbox_interface` | **Fakih** | `components/blackbox_interface/` | `CANONICAL` | `16/16` Interface/OLED/Lease PASS |
| `main/` | **Trialdy** (`7b51c38`) | `main/main.c`, `main/app_*.c`, `main/board_config.h` | `CANONICAL` | ESP-IDF v5.4.4 build PASS (`939,460 B`) |

> **Keselamatan Hardware:** Hardware fisik (`UNVERIFIED ON HARDWARE`) belum diuji. Gunakan `sdkconfig.defaults` (16 MB Flash, 8 MB Octal PSRAM) dan ikuti checklist bring-up sebelum flashing.
