# Status Verifikasi Kanonis (Phase 13)

| Suite / Target | Perintah / Lokasi | Hasil | Catatan |
|---|---|---|---|
| **BMI160 SPI Host Mock** | `tests/test_bmi160_spi_host.c` | **7/7 PASS** | Menguji `CHIP_ID=0xD1`, framing SPI, `PMU_STATUS`, scaling `mg`/`mdps`, rollback, `deinit` |
| **Interface, OLED & Lease Host** | `tests/test_blackbox_interface_host.c`, `tests/test_oled_ssd1306_host.c` | **10/10 + 5/5 PASS** | Menguji SoftAP/HTTP, OLED `128x32` (I2C1), dan LED disabled (`GPIO_NUM_NC`) pada sumber kanonis |
| **BMI160 SPI & Core->Storage E2E** | `tests/test_bmi160_spi_host.c`, `tests/test_bmi160_e2e_host.c` | **7/7 + E2E PASS** | Menguji driver `bb_bmi160_spi.c` dan alur `BB_SENSOR_BMI160_SPI (3)` melalui `blackbox_core` -> `blackbox_storage` |
| **ESP-IDF v5.4.4 Native Build** | `idf.py -B C:\tmp\bb_p13b_safe build` & `bb_p13b_prop` | **PASS (exit 0)** | Default safe (819,392 B) & `BB_PROFILE_TRIALDY_PROPOSED` (923,704 B, compile/link only); **UNVERIFIED ON HARDWARE** |
| **Storage Host** | `tests/test_blackbox_storage_host.c` | **9/9 PASS** *(Phase 12D)* | `blackbox_storage.c` tidak diubah |
| **Core & LwRB** | `components/blackbox_core/tests/` | **PASS** *(Phase 12D)* | `blackbox_core` tidak diubah |
| **ESP-IDF v5.4.4 Firmware** | `idf.py -B build_safe build` & `build_trialdy_proposed` | **BLOCKED (Env)** | `idf5.4_py3.13_env` tidak ditemukan di mesin lokal; belum di-build di Phase 13 |
| **Hardware Fisik** | — | **UNVERIFIED** | Belum ada flashing atau uji fisik |
