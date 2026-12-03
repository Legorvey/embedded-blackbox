# Upstream Synchronization Prompt (`trialdy`)

Fetch `trialdy/main` manually (`git fetch --no-tags trialdy`), diff against the recorded SHA in `UPSTREAM_SYNC.md` (`3b734543416dc2e246be2548b594670d9e1427af`), and inspect upstream-only changes. Reconcile reviewed deltas into canonical `components/blackbox_core/` and `main/` while preserving:
- `components/blackbox_storage/` (canonical Aditya baseline)
- Hardened `blackbox_imu_spi/`, `blackbox_imu_i2c/`, and `blackbox_interface/` (including `bb_interface_set_led_gpio()`)
- `GPIO_NUM_NC` and `BB_ENABLE_OLED=0` safe defaults in `main/board_config.h`
- LwRB MIT `LICENSE` and `UPSTREAM.md`

Do not merge unrelated histories or overwrite entire component directories. Run host regression suites and native ESP-IDF v5.4.4 builds, then update `UPSTREAM_SYNC.md` with the new SHA.
