# Status Verifikasi Kanonis (Phase 15F)

| Suite / Target | Perintah / Lokasi | Hasil | Catatan |
|---|---|---|---|
| **Core FSM E2E Integration** | `tests/test_core_fsm_host.c` | **PASS (exit 0)** *(Phase 15E)* | 6-axis `bb_sample_msg_t -> bb_core_fsm -> blackbox_core -> Storage -> CSV/CRC32` (ID `1` & `3`, signed gyro), invalid/stale rejection, boot-time trigger fallback (`TRIG_SPI`), `q_write_req` drop, token mismatch, bounded fairness, post-capture timeout, degraded no-SD, stale health |
| **Core & LwRB** | `components/blackbox_core/tests/test_lwrb.c`, `test_core.c` | **PASS (exit 0)** *(Phase 15E)* | `sizeof(bb_sample_t) == 40 B`, `test_six_axis_gyro_retention` + all existing Core/LwRB assertions |
| **Contracts + Scheduling Host** | `tests/test_contracts_host.c` | **PASS (exit 0)** *(Phase 15E)* | `bb_sample_t` (`40 B`), `bb_sample_msg_t` (`48 B`), 6-axis `bb_storage_writer_convert_request()`, `gyro_valid==0` zero-fill for ADXL345 (`2`) |
| **Storage Host (Fault & Timing)** | `tests/test_blackbox_storage_host.c` | **13/13 PASS (exit 0)** *(Phase 15E)* | 12 baseline/timing/fault tests + `test_event_id_continuity_unbounded_scan` (`>128` files, `.TMP`/malformed ignored, `BB_STORAGE_MAX_EVENT_ID` exhaustion) |
| **Interface & Reader-Lease Host** | `tests/test_blackbox_interface_host.c` | **12/12 PASS (exit 0)** *(Phase 15E)* | MinGW GCC `-std=gnu11 -Wall -Wextra -Werror` |
| **OLED SSD1306 & UI Task Host** | `tests/test_oled_ssd1306_host.c` | **7/7 PASS (exit 0)** *(Phase 15E)* | MinGW GCC `-std=gnu11 -Wall -Wextra -Werror` |
| **MPU6050 I2C + Acq Host** | `tests/test_mpu6050_i2c_host.c` | **7/7 PASS (exit 0)** *(Phase 15E)* | Strict `WHO_AM_I == 0x68`, bounded `io_timeout_ms <= 10 ms` |
| **BMI160 SPI + Acq Host** | `tests/test_bmi160_spi_host.c` | **12/12 PASS (exit 0)** *(Phase 15E)* | `>= 12 ms` ODR settle + `STATUS` DRDY polling |
| **BMI160 Core->Storage E2E** | `tests/test_bmi160_e2e_host.c` | **PASS (count=5, exit 0)** *(Phase 15E)* | `BB_SENSOR_BMI160_SPI=3` + `BB_SENSOR_ADXL345_SPI=2` backward-compat |
| **ESP-IDF v5.4.4 Safe Build** | `idf.py build` (default `GPIO_NUM_NC`) | **PASS (exit 0)** *(Phase 15E)* | Binary `831,488 B` (`total_size 831,368 B`), `DIRAM 191,787 / 341,760 B` (`56.12%`), `IRAM 16,383 / 16,384 B`, `0` project warnings; `core_fsm_task` + `storage_writer_task` linked, `capture_core_task` absent |
| **ESP-IDF v5.4.4 Proposed Build** | `idf.py -DCMAKE_C_FLAGS="-DBB_PROFILE_TRIALDY_PROPOSED=1" build` | **PASS (exit 0)** *(Phase 15E)* | Binary `937,232 B`, `DIRAM 200,351 / 341,760 B` (`58.62%`), `IRAM 16,383 / 16,384 B`, `0` project warnings; `core_fsm_task`, `bmi_acq_task`, `mpu_acq_task`, `storage_writer_task`, `bb_storage_get_event_id_state` linked, `capture_core_task` absent; **UNVERIFIED ON HARDWARE** |
| **Hardware Fisik & FreeRTOS Runtime** | — | **UNVERIFIED** | Belum ada flashing, uji fisik sensor/SD/OLED/SoftAP, atau pengukuran WCET/heap/stack HWM fisik |

## Distinctions & Open Boundaries (Phase 15F)

- **Canonical Host/Build Verification:** All host suites above (`PASS`, exit 0) and ESP-IDF v5.4.4 Safe (`831,488 B`) + Proposed/OLED-enabled (`937,232 B`, `BB_ENABLE_OLED=1`) builds are verified on `feat/monorepo` (`02160d3`).
- **Trialdy-Reported Hardware Results:** Legacy `test_sd` / `test_hw` results reported by Trialdy apply to his pre-migration baseline (`3b73454`), **not** the canonical five-owner build.
- **Pending Integrated Hardware Verification:** Full five-owner runtime on ESP32-S3 hardware is **UNVERIFIED**.
- **Optional OLED Activation:** `BB_ENABLE_OLED` defaults to `0` (safe); `BB_PROFILE_TRIALDY_PROPOSED` enables `BB_ENABLE_OLED=1`.
- **Unresolved MPU `WHO_AM_I` Compatibility:** Canonical driver enforces strict `0x68`; hardware variants returning `0x70`/`0x69` remain unresolved until hardware bring-up.
- **Deferred Runtime Trigger Failover:** Boot-time trigger fallback (`TRIG_SPI`) is active; runtime failover between sensors is explicitly deferred.
- **Ingestion Timestamp Semantics:** Sample timestamps use ingestion/scheduling epoch (`bb_sched_epoch_t`), not hardware FIFO timestamps.
- **WCET & Resource Targets:** FreeRTOS stack/heap/WCET figures are design targets until measured on physical hardware.

## Remaining Hardware Acceptance Checklist

- [ ] Confirm validated SD module, power configuration, and microSD card.
- [ ] Resolve MPU `WHO_AM_I` identity compatibility on target hardware.
- [ ] Verify SoftAP discovery and HTTP access.
- [ ] Verify both IMUs (MPU6050 I2C + BMI160 SPI), OLED, and SD on hardware.
- [ ] Demonstrate full event capture, CSV CRC32, and HTTP download.
- [ ] Verify reboot event ID continuity.
- [ ] Exercise no-SD and controlled sensor-failure scenarios.
- [ ] Test concurrent HTTP download during event capture.
- [ ] Measure sampling rates, drops, write latency, minimum heap, and stack HWM.

## Phase 16B — Post-Reconciliation Stabilization (2026-12-05)

- **Integrated Upstream SHA:** `7b51c3857a89079f9fefc0751bccc0f972038fef` (Trialdy-first reconciliation on `feat/monorepo`).
- **PSRAM / Flash Fix:** Removed stale `sdkconfig` (`4MB`, `CONFIG_SPIRAM` unset) and regenerated from `sdkconfig.defaults` (`16MB` Flash, `CONFIG_SPIRAM=y`, `CONFIG_SPIRAM_MODE_OCT=y`, `CONFIG_SPIRAM_SPEED_80M=y`, `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y`).
- **Memory Footprint (`esp_idf_size` & linker map):**
  - `s_event_buf` (80,040 B), `s_writer_samples` (80,040 B), and `s_history_mem` (40,041 B) placed in `.ext_ram.bss` (Octal PSRAM, 212,780 B total).
  - Static D/IRAM reduced from 325,287 B (95.18%) to **121,307 B (35.5% used, 220,453 B remaining)**.
  - Total image size: **939,460 B** (`0xe5650` B, 55% app partition free).
- **Capture & Storage Contracts:** `BB_PRE_COUNT=1000`, `BB_POST_COUNT=1000`, `BB_EVENT_CAPACITY=2001 <= BB_STORAGE_MAX_SAMPLES (2048)`, `BB_MAX_POST_US=6500000ULL` (halved to 500+500 in single-IMU mode), signed 6-axis CSV v1, `bb_take_event`/`bb_complete` token lifecycle, and `bb_storage_find_max_event_id()` continuity verified in source.
- **Host Regression (`tests/run_tests.ps1`):**
  - `blackbox_core / test_lwrb`: **PASS**
  - `blackbox_core / test_core`: **PASS**
  - `blackbox_storage / test_blackbox_storage_host`: **10/11 PASS** (1 fail in `test_csv_serialization_and_crc32` line 539 due to `tdm64-1` GCC 4.9.2 MSVCRT `snprintf` small-buffer return value).
  - Obsolete Phase 15-only host tests (`test_contracts_host.c`, `test_core_fsm_host.c`, `test_bmi160_e2e_host.c`, `test_blackbox_interface_host.c`, `test_oled_ssd1306_host.c`, `test_mpu6050_i2c_host.c`, `test_bmi160_spi_host.c`) excluded from runner.
- **Hardware Status:** `UNVERIFIED ON HARDWARE` (physical bring-up, runtime free heap, stack HWM, v474 SD on SPI2, IMUs, OLED, and Wi-Fi HTTP download pending).

## Phase 16C — Final Reconciliation Checkpoint (2026-12-05)

- **Host Regression (`tests/run_tests.ps1`, `-D__USE_MINGW_ANSI_STDIO=1`):** **PASS (exit 0)** across all 3 reconciled suites:
  - `blackbox_core / test_lwrb`: **PASS**
  - `blackbox_core / test_core`: **PASS**
  - `blackbox_storage / test_blackbox_storage_host`: **11/11 PASS** (resolved `tdm64-1` GCC 4.9.2 MSVCRT `snprintf` `-1` truncation return in `test_csv_serialization_and_crc32:539`).
- **Retired Phase 15 Host Coverage (Not Replaced):** `test_contracts_host.c`, `test_core_fsm_host.c`, `test_bmi160_e2e_host.c`, `test_blackbox_interface_host.c`, `test_oled_ssd1306_host.c`, `test_mpu6050_i2c_host.c`, and `test_bmi160_spi_host.c` remain excluded; peripheral/interface/FSM-to-storage E2E is **not** covered by host regression.
- **Native Build Evidence (Reused from Phase 16B):** `16 MB` Flash, `8 MB` Octal PSRAM @ `80 MHz`, `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y`, Static D/IRAM `121,307 B` (35.5%), Image `939,460 B`.
- **Stale `sdkconfig` Safeguard:** `sdkconfig` is git-ignored; verify `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y` and `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y` before deployment builds, or delete `sdkconfig` and run `idf.py reconfigure` from `sdkconfig.defaults` (preserving any custom overrides).
- **Hardware Status:** `UNVERIFIED ON HARDWARE` (physical acceptance with Trialdy pending).
