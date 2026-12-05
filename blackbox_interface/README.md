# `blackbox_interface` — Wi-Fi SoftAP, HTTP & OLED

## Responsibility
Provides the user-facing local telemetry and retrieval layer on **Core 0**:
- Wi-Fi SoftAP (`BlackBox_ESP32S3`, IP `192.168.4.1`).
- HTTP server (`/` status dashboard and `/download?file=E0000001.CSV` with reader-lease).
- 128x32 SSD1306 OLED status display on `I2C_NUM_1` (`GPIO 1` SDA, `GPIO 2` SCL, `0x3C`) refreshed at 2 Hz.

## Source & Header Files
- Public header: `include/blackbox_interface.h`
- Implementation: `blackbox_interface.c`
- Build manifest: `CMakeLists.txt`

## Public API & Contract
- `bb_interface_set_oled_i2c(i2c_port, sda_io, scl_io, addr)`: Configures optional OLED pins before initialization (`GPIO_NUM_NC` disables OLED).
- `bb_interface_init(void)`: Initializes OLED (if enabled), `esp_netif`, event loop, and Wi-Fi SoftAP.
- `bb_interface_start(void)`: Starts SoftAP, HTTP server, and `ui_oled_task` (Core 0, Prio 2, 4096 B stack).
- `bb_interface_update_status(const bb_interface_status_t *new_status)` / `bb_interface_get_status(void)`: Spinlock-protected status snapshot (`BOOT`, `IDLE`, `RECORDING`, `FAULT`, IMU/SD flags, `event_count`).

## Dependencies
- `blackbox_storage` (for `bb_storage_list_events()` and reader-lease CSV downloads).
- ESP-IDF `esp_wifi`, `esp_http_server`, `esp_netif`, `driver/i2c_master`.

## Error Handling
- OLED I2C errors increment an error streak (`BB_OLED_MAX_ERR_STREAK = 5`) and disable further OLED writes without halting Wi-Fi/HTTP.
- HTTP `/download` acquires a `blackbox_storage` reader-lease and releases it on completion or socket error.

## Testing
Run the host mock tests via the relocated runner:
```powershell
powershell -ExecutionPolicy Bypass -File support\testing\host\run_tests.ps1
```
Host test sources: `support/testing/host/test_blackbox_interface_host.c`, `support/testing/host/test_oled_ssd1306_host.c`.

## Ownership
- **Primary Owner:** Ahmad Fakih Fajri
- **Integration:** Trialdy Yudis Putra (`main/main.c`)
