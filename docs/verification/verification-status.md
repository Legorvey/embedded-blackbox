# Status Verifikasi Kanonis (Phase 15B)

| Suite / Target | Perintah / Lokasi | Hasil | Catatan |
|---|---|---|---|
| **Storage Host (Fault & Timing)** | `tests/test_blackbox_storage_host.c` | **12/12 PASS** *(Phase 15B)* | 9 baseline + 3 baru (writer fault/recovery, reader-lease during write fault, deterministic timing); MinGW GCC 4.9.2 `-Wall -Wextra -Werror` |
| **Contracts + Storage Writer Host** | `tests/test_contracts_host.c` | **PASS** *(Phase 15B)* | `bb_sample_msg_t` (`48 B`), sensor IDs (`1/2/3`), `bb_storage_writer_convert_request()`, `bb_storage_writer_process_request()`, fault/timing checks |
| **BMI160 SPI & Core->Storage E2E** | `tests/test_bmi160_spi_host.c`, `tests/test_bmi160_e2e_host.c` | **7/7 + E2E PASS** | `test_bmi160_e2e_host.c` diverifikasi ulang di Phase 15B (exit 0) |
| **Interface, OLED & Lease Host** | `tests/test_blackbox_interface_host.c`, `tests/test_oled_ssd1306_host.c` | **10/10 + 5/5 PASS** | `test_blackbox_interface_host.c` diverifikasi ulang di Phase 15B (10/10 PASS, exit 0) |
| **ESP-IDF v5.4.4 Native Build** | `idf.py -B C:\tmp\bb_p15b_prop -DCMAKE_C_FLAGS="-DBB_PROFILE_TRIALDY_PROPOSED=1" build` | **PASS (exit 0)** *(Phase 15B)* | `924,872` B (`DIRAM 201,167 B` / `58.86%`), `0` project warnings, ELF symbols terverifikasi (`storage_writer_task` tunggal); **UNVERIFIED ON HARDWARE** |
| **Core & LwRB** | `components/blackbox_core/tests/` | **PASS** *(Phase 12D)* | `blackbox_core` tidak diubah |
| **Hardware Fisik & FreeRTOS Runtime** | — | **UNVERIFIED** | Belum ada flashing, uji WCET `<= 300 ms`, atau pengukuran stack HWM fisik |
