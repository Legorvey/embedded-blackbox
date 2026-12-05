# Upstream Synchronization Log

## Integrated Upstream State

- **Active Canonical Branch:** `feat/monorepo`
- **Previous Integrated Upstream SHA:** `3b734543416dc2e246be2548b594670d9e1427af`
- **Current Integrated Upstream SHA:** `7b51c3857a89079f9fefc0751bccc0f972038fef`
- **Upstream Commits Integrated:**
  - `47daa58` — I2C transaction still failed
  - `7b51c38` — FreeRTOS clean, Time Scheduling implemented

## Path Mapping (Trialdy Upstream -> Canonical Repository)

Trialdy's upstream repository continues to use `components/<component>/`, while this canonical repository places the five team components at root:

| Trialdy Upstream Path | Canonical Repository Path |
|---|---|
| `components/blackbox_core/` | `blackbox_core/` |
| `components/blackbox_storage/` | `blackbox_storage/` |
| `components/blackbox_imu_spi/` | `blackbox_imu_spi/` |
| `components/blackbox_imu_i2c/` | `blackbox_imu_i2c/` |
| `components/blackbox_interface/` | `blackbox_interface/` |
| `main/` | `main/` |
| `test_hw/` | `support/testing/test_hw/` |
| `test_sd/` | `support/testing/test_sd/` |

## Adopted Upstream Changes (Trialdy-First Baseline)

1. **Core (`components/blackbox_core/`):**
   - Added `int32_t gyro_mdps[3]` to `bb_sample_t` in `blackbox_core.h` (40-byte aligned).
   - Updated `components/blackbox_core/tests/test_core.c`.
2. **Application & FreeRTOS Tasking (`main/`):**
   - Adopted `main/main.c`, `main/app_tasks.h`, `main/app_mpu_task.c`, `main/app_bmi_task.c`, `main/app_storage_task.c`, `main/board_config.h`, and `main/CMakeLists.txt`.
   - Dual-core schedule: Core 1 (`core_fsm_task` Prio 10, `app_bmi_task` Prio 9 with +5 ms phase offset, `app_mpu_task` Prio 8); Core 0 (`app_storage_task` Prio 6, `blackbox_interface` HTTP/SoftAP/OLED).
3. **Hardware & Board Configuration (`main/board_config.h`, `sdkconfig.defaults`):**
   - Target: ESP32-S3-WROOM-1-N16R8 (16 MB Flash, 8 MB Octal PSRAM `CONFIG_SPIRAM_MODE_OCT=y`).
   - `CONFIG_FATFS_LFN_NONE=y` (strict 8.3 filenames, no heap LFN).
   - microSD v474 on SPI2, BMI160 on SPI3 (2 MHz, CS GPIO4), GY-521 MPU6050 on I2C0 (100 kHz, SDA GPIO17, SCL GPIO18), SSD1306 128x32 OLED enabled on I2C1 (SDA GPIO1, SCL GPIO2).
   - Capture window: 5s pre + 5s post (`BB_PRE_COUNT=1000`, `BB_POST_COUNT=1000`, `BB_EVENT_CAPACITY=2001`) in `EXT_RAM_BSS_ATTR` PSRAM.
4. **Drivers & Interface:**
   - `blackbox_imu_i2c`: accepts MPU-6050 (`0x68`) and compatible GY-521 dies (`0x70..0x75`), performs `PWR_MGMT_1=0x80` reset before wake.
   - `blackbox_imu_spi`, `blackbox_interface`, and `blackbox_storage` reconciled to `7b51c38`.
5. **Diagnostic Projects:**
   - Integrated `test_sd/` and `test_hw/` as independent diagnostic projects (excluded from root `CMakeLists.txt`).

## Superseded Phase 15 Provisional Implementations

Retired to maintain a single active owner per peripheral and one Core FSM owner:
- `main/bb_core_fsm.c`, `main/bb_core_fsm.h`
- `components/blackbox_contracts/`
- `components/blackbox_imu_i2c/bb_mpu6050_acq.c`, `components/blackbox_imu_i2c/include/bb_mpu6050_acq.h`
- `components/blackbox_imu_spi/bb_bmi160_acq.c`, `components/blackbox_imu_spi/include/bb_bmi160_acq.h`, `components/blackbox_imu_spi/bb_bmi160_spi.c`, `components/blackbox_imu_spi/include/bb_bmi160_spi.h`
- `components/blackbox_interface/bb_oled_ssd1306.c`, `components/blackbox_interface/include/bb_oled_ssd1306.h`, `components/blackbox_interface/Kconfig`
- `components/blackbox_storage/blackbox_storage_writer.c`, `components/blackbox_storage/include/blackbox_storage_writer.h`, `components/blackbox_storage/bb_storage_internal.h`

## Verification Results

- **Storage Host & Cross-Compile Suite (`components/blackbox_storage/tests/run_tests.ps1`):** `PASS` (11/11 host tests passed; `xtensa-esp-elf-gcc` cross-compile 0 warnings).
- **ESP-IDF v5.4.4 `esp32s3` Build (`idf.py build` + `idf.py size`):** `PASS` (exit code 0).
  - Total image size: `931140` bytes (`bootloader.bin`: `0x51c0` bytes, 36% free).
  - DIRAM: `325287 / 341760` bytes (`95.18%` used, `16473` bytes remaining).
  - IRAM: `16383 / 16384` bytes (`99.99%` used, `1` byte remaining).
- **Legacy `tests/run_tests.ps1`:** Not applicable to `7b51c38` (references retired Phase 15 provisional modules).

## Remaining Hardware Acceptance Tasks

- Physical microSD v474 media insertion, mount, and end-to-end event CSV persistence verification (SD media was reported unavailable during latest team test).
- Physical shock-trigger end-to-end verification across MPU6050 + BMI160 + OLED + SoftAP HTTP download.

## Phase 16B Stabilization (2026-12-05)

- **Upstream SHA:** `7b51c3857a89079f9fefc0751bccc0f972038fef` (unchanged).
- **PSRAM & Flash:** `sdkconfig` regenerated from `sdkconfig.defaults` for ESP32-S3-N16R8 (16 MB Flash, 8 MB Octal PSRAM, `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y`), moving 200,121 B of capture/staging buffers into `.ext_ram.bss` and reducing static D/IRAM to 121,307 B (35.5%).
- **Host Runner:** `tests/run_tests.ps1` updated to run reconciled `test_lwrb`, `test_core`, and `components/blackbox_storage/tests/test_blackbox_storage_host.c`.
- **Hardware:** `UNVERIFIED ON HARDWARE`.
