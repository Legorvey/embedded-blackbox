# Status Verifikasi Kanonis (Phase 13)

| Suite / Target | Perintah / Lokasi | Hasil | Catatan |
|---|---|---|---|
| **BMI160 SPI Host Mock** | `tests/test_bmi160_spi_host.c` | **7/7 PASS** | Menguji `CHIP_ID=0xD1`, framing SPI, `PMU_STATUS`, scaling `mg`/`mdps`, rollback, `deinit` |
| **Interface, OLED & Lease Host** | `interface_integration_workbench/tests/run_interface_tests.ps1` | **16/16 PASS** | Menguji SoftAP/HTTP, OLED `128x32`/`128x64` candidate, dan reader-lease |
| **Storage Host** | `tests/test_blackbox_storage_host.c` | **9/9 PASS** *(Phase 12D)* | `blackbox_storage.c` tidak diubah |
| **Core & LwRB** | `components/blackbox_core/tests/` | **PASS** *(Phase 12D)* | `blackbox_core` tidak diubah |
| **ESP-IDF v5.4.4 Firmware** | `idf.py -B build_safe build` & `build_trialdy_proposed` | **BLOCKED (Env)** | `idf5.4_py3.13_env` tidak ditemukan di mesin lokal; belum di-build di Phase 13 |
| **Hardware Fisik** | — | **UNVERIFIED** | Belum ada flashing atau uji fisik |
