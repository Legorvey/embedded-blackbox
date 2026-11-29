# Modul `blackbox_interface` — Wi-Fi SoftAP, HTTP Server & LED

- **Pemilik:** **Fakih** (Terkonfirmasi).
- **Kiriman Asli:** `blackbox_interface/components/blackbox_interface/include/blackbox_interface.h` *(local-only, git-ignored)* (PlatformIO + ESP-IDF `6.1.0`, `/download` stub statis, OLED `ESP_LOGI`).
- **Versi Hardened (Workbench):** `interface_integration_workbench/components/blackbox_interface/include/blackbox_interface.h` *(local-only, git-ignored)* (native **ESP-IDF v5.4.4**, terintegrasi dengan `blackbox_storage`, `16/16` host test, build gabungan `920,076` B).

## Adaptasi yang Diperlukan untuk DC Power Glitch Blackbox

1. **Telemetri Status & JSON Portal (`FR-06`):** Memperbarui `bb_interface_status_t`, halaman HTML `/`, dan endpoint status JSON agar menampilkan status `MCP3008` / `INA219` serta nilai `rail_mv`, `bus_mv`, `current_ma`, `power_mw` (menggantikan flag `imu_i2c_ok` / `imu_spi_ok`).
2. **Adopsi Reader-Lease APIs (`NFR-05`):** Mengganti `fopen`/`fread` langsung di handler `/download` dengan API *reader-lease* Phase 11 (`bb_storage_open_completed_event()`, `bb_storage_read_event_chunk()`, `bb_storage_close_event_reader()`).
3. **OLED I2C Mutex:** Berbagi `I2C_NUM_0` bersama `INA219` di bawah proteksi mutex FreeRTOS ($\le 20\text{ ms}$ timeout) dengan laju refresh $\le 5\text{ Hz}$.
