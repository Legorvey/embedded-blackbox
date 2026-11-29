# Phase 11 — Hardware Configuration, Memory Budget & Integration Safety

**Date:** 2026-11-29  
**Branch:** `feat/system-integration`  
**Status:** Software integration-safety complete; hardware specifications and Core source remain `TBD`.

---

## 1. Storage Reader-Lifetime Safety (Canonical `blackbox_storage`)

Implemented in `components/blackbox_storage/include/blackbox_storage.h` and `blackbox_storage.c`:

- **Runtime info:** `bb_storage_get_runtime_info()` exposes the active `mount_point` and `max_open_files`.
- **Bounded reader leases:** `bb_storage_open_completed_event()`, `bb_storage_read_event_chunk()`, `bb_storage_close_event_reader()`, and `bb_storage_get_active_reader_count()`.
- **Writer reservation:** Reserves at least 1 open-file slot for `bb_storage_write_event()` (`max_readers = max_open_files - 1`, max `BB_STORAGE_MAX_READER_SLOTS = 15`).
- **Deinit synchronization:** `bb_storage_deinit()` sets `unmounting = true` under the Storage mutex and rejects unmount with `ESP_ERR_INVALID_STATE` while `active_readers > 0`.
- **Non-blocking reads:** Chunk reads (`fread`) execute without holding the Storage mutex so slow HTTP transfers do not block event writes.
- **Verification log:** 9/9 host tests (including `test_reader_lease_and_deinit_safety`) and `esp32s3` cross-compilation (`0 warnings`) recorded in [`../evidence/phase11-reader-lease-host-test-log.txt`](../evidence/phase11-reader-lease-host-test-log.txt).

---

## 2. Configuration Alignment (`sdkconfig.defaults`)

Canonical `embedded-blackbox-storage-starter/sdkconfig.defaults` and `interface_integration_workbench/esp_idf_verify/sdkconfig.defaults` are aligned:

- `CONFIG_IDF_TARGET="esp32s3"`
- `CONFIG_FATFS_LFN_HEAP=y`, `CONFIG_FATFS_MAX_LFN=64`, `CONFIG_FATFS_FS_LOCK=16`
- `CONFIG_FREERTOS_HZ=1000`
- `CONFIG_ESP_MAIN_TASK_STACK_SIZE=6144`
- Proposed bus topology (unconfirmed): `SPI2_HOST` for microSD (Storage), `SPI3_HOST` for ADXL345, shared `I2C_NUM_0` (`driver/i2c_master.h`) for MPU6050 + optional SSD1306.

---

## 3. Partition & Memory Budget (ESP-IDF v5.4.4 `esp32s3`)

| Build Target | Binary / Image Size | App Partition (1 MiB) | Static DIRAM Used | Static DIRAM Remaining |
|---|---|---|---|---|
| Canonical Storage (`embedded_blackbox.bin`) | 205,056 B (`0x32100`) | 80% free | 56,211 B (16.45%) | 285,549 B |
| Combined Interface + Storage (`blackbox_interface_verify.bin`) | 920,076 B | ~12% free | 119,139 B (34.86%) | 222,621 B |

- **Sample capacity arithmetic:** 2 sensors × 100 Hz × (5 s pre + 5 s post) = **2,000 samples**, leaving **48 samples** of boundary margin within `BB_STORAGE_MAX_SAMPLES = 2048`.
- **Core + Wi-Fi RAM note:** With 222,621 B static DIRAM remaining before Core, duplicating two 2,048-sample buffers plus Wi-Fi SoftAP/lwIP heap (~60–80 KiB) and task stacks (~20–24 KiB) is tight on internal SRAM alone. A 2 MiB app partition (on >= 4 MiB flash) is recommended for the combined firmware.

---

## 4. Hardware Configuration Checklist

| Item | Current / Proposed Value | Status |
|---|---|---|
| ESP32-S3 board model | `TBD` | Unconfirmed |
| Flash & PSRAM | `TBD` (4 MiB+ flash recommended for 2 MiB app partition) | Unconfirmed |
| SPI bus ownership | `SPI2_HOST` (Storage), `SPI3_HOST` (ADXL345) | Proposed |
| I2C bus ownership | `I2C_NUM_0` (`driver/i2c_master.h`) shared MPU6050 + OLED | Proposed |
| GPIO assignments | `GPIO_NUM_NC` (-1) | `TBD` |
| microSD electrical requirements | 3.3 V, pull-ups, decoupling | `TBD` |
| OLED controller, resolution, address | SSD1306 128x64 @ `0x3C` (disabled by default) | Optional / `TBD` |
| Final partition selection | `1 MiB` default (`2 MiB` recommended for combined) | `TBD` |
