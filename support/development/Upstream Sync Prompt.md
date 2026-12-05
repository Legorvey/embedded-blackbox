# Upstream Synchronization Prompt (`trialdy`)

Fetch `trialdy/main` manually (`git fetch --no-tags trialdy`), diff against the recorded SHA in `support/documentation/Upstream Sync.md` (`7b51c3857a89079f9fefc0751bccc0f972038fef`), and inspect upstream-only changes.

Map Trialdy's `components/<component>/` paths to this repository's root `<component>/` directories (`test_hw/` -> `support/testing/test_hw/`, `test_sd/` -> `support/testing/test_sd/`), while preserving:
- `blackbox_storage/` (canonical Aditya baseline)
- Hardened `blackbox_imu_spi/`, `blackbox_imu_i2c/`, and `blackbox_interface/` (including `bb_interface_set_led_gpio()`)
- `main/board_config.h` safe defaults
- LwRB MIT `LICENSE` and `UPSTREAM.md`

Do not merge unrelated histories, require Trialdy to reorganize his repository, or overwrite entire component directories. Run `support/testing/host/run_tests.ps1` and native ESP-IDF v5.4.4 `idf.py build`, then update `support/documentation/Upstream Sync.md` with the new SHA.
