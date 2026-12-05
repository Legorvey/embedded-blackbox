# Upstream Synchronization Record

- **Canonical Repository (`origin`):** `https://github.com/Legorvey/embedded-blackbox.git`
- **Contributor Upstream (`trialdy`):** `https://github.com/V0ire/esp32s3-motion-blackbox.git`
- **Source Branch:** `main`
- **Imported Upstream Commit SHA:** `3b734543416dc2e246be2548b594670d9e1427af`
- **Active Canonical Branch:** `feat/monorepo`
- **Authorization:** Team-confirmed Motion Event Black Box architecture, Trialdy Core/orchestration baseline, and contributor redistribution/adaptation permission.

## Component Provenance & Attribution

| Component | Source / Provenance | Primary Author / Submitter | Status |
|---|---|---|---|
| `components/blackbox_storage/` | Canonical `e8e99b2` (unchanged) | Aditya | Canonical, hardened, 9/9 host tests |
| `components/blackbox_core/` | `trialdy/main` (`3b73454`) + LwRB (MIT) | Trialdy | Canonical Core & LwRB |
| `components/blackbox_imu_spi/` | Hardened `imu_integration_workbench/` | Abraham (dual-IMU package; authorship boundaries pending) | Canonical, adapted to Core |
| `components/blackbox_imu_i2c/` | Hardened `imu_integration_workbench/` | Dzikra (MPU6050) / Abraham | Canonical, adapted to Core |
| `components/blackbox_interface/` | Hardened `interface_integration_workbench/` | Fakih | Canonical, adapted to Core + LED adapter |
| `main/`, `CMakeLists.txt`, `partitions.csv`, `sdkconfig.defaults` | `trialdy/main` (`3b73454`) | Trialdy | Canonical with `GPIO_NUM_NC` safety guards |

## Local Modifications & Deviations

1. **`components/blackbox_interface/`**: Added `bb_interface_set_led_gpio(gpio_num_t)` compatibility adapter so `main/main.c` calls it unchanged while preserving hardened Wi-Fi/HTTP/OLED/reader-lease behavior.
2. **`main/board_config.h`**: Preserved `GPIO_NUM_NC` and `BB_ENABLE_OLED=0` safe defaults; added `BB_SPI_SENSOR_BACKEND` (`BB_SPI_BACKEND_BMI160` default, `BB_SPI_BACKEND_ADXL345` legacy) and `BB_PROFILE_TRIALDY_PROPOSED` / `BB_BUILD_TEST_ENABLE_ALL` (`COMPILE/LINK TEST ONLY â€” DO NOT FLASH`).
3. **`components/blackbox_imu_spi/`**: Added native ESP-IDF v5.4.4 BMI160 SPI driver (`bb_bmi160_spi.c`, `include/bb_bmi160_spi.h`) while preserving ADXL345 (`blackbox_imu_spi.c/.h`).
5. **Phase 13B Verification & Alignment**: Recovered ESP-IDF v5.4.4 native builds (default safe + `BB_PROFILE_TRIALDY_PROPOSED`), verified BMI160 Core->Storage E2E (`BB_SENSOR_BMI160_SPI = 3`), moved Interface/OLED 128x32 host tests to canonical `tests/`, and updated `blackbox_interface.c` status label to `BMI160 SPI`. Upstream SHA unchanged.
5. **`components/blackbox_interface/Kconfig`**: Updated `BB_INTERFACE_LED_GPIO` default to `-1` (disabled; GPIO2 allocated to `OLED_SCL`) and `BB_INTERFACE_OLED_HEIGHT` default to `32`.

## Licenses & Third-Party Notices

- **LwRB (`components/blackbox_core/vendor/lwrb/`):** MIT License preserved (`LICENSE`, `UPSTREAM.md`), including Trialdy's whole-record overwrite extension (`lwrb_ex.c`).

## Future Upstream Synchronization Workflow

1. Manually fetch upstream: `git fetch --no-tags trialdy`
2. Compare recorded SHA (`3b734543416dc2e246be2548b594670d9e1427af`) against `trialdy/main`.
3. Inspect upstream deltas: `git diff 3b734543416dc2e246be2548b594670d9e1427af..trialdy/main --stat`
4. Reconcile reviewed changes into canonical components without merging unrelated histories or overwriting `blackbox_storage/` and peripheral hardening.
5. Preserve `GPIO_NUM_NC` defaults and `board_config.h` safety guards.
6. Run host regression suites (Storage, Core, LwRB, IMU, Interface/OLED) and native ESP-IDF v5.4.4 builds.
7. Update the recorded SHA in this file only after successful verification.

## Phase 15F Upstream Reconciliation Checklist

- [ ] Fetch and selectively reconcile Trialdy's actual source changes (`git fetch --no-tags trialdy`) against `3b734543416dc2e246be2548b594670d9e1427af`.
- [ ] Preserve five-owner FreeRTOS topology, `GPIO_NUM_NC` defaults, `format_if_mount_failed == false`, and `blackbox_storage/` hardening.
- [ ] Re-run host regression suites and ESP-IDF builds after reconciliation.
