# Status Verifikasi Kanonis (Phase 15D)

| Suite / Target | Perintah / Lokasi | Hasil | Catatan |
|---|---|---|---|
| **Interface & Reader-Lease Host** | `tests/test_blackbox_interface_host.c` | **12/12 PASS (exit 0)** *(Phase 15D)* | `8192 B` httpd Core 0 Prio 5, `4096 B` UI Core 0 Prio 2, Storage reader-lease (`bb_storage_open/read/close_event_reader`) & writer-slot cap, snapshot `UNAVAILABLE`/`INIT_ONLY`/`OK`, write duration display, duplicate init/start rejection; MinGW GCC `-std=gnu11 -Wall -Wextra -Werror` |
| **OLED SSD1306 & UI Task Host** | `tests/test_oled_ssd1306_host.c` | **7/7 PASS (exit 0)** *(Phase 15D)* | 128x32 `I2C_NUM_1` (`GPIO1/2`, `0x3C`, `512 B` active FB, page 0..3 bounds), `bb_interface_validate_ui_task_config()`, `bb_interface_get_ui_stats()` (`frames_rendered`, `i2c_errors`, `max_flush_us`, `stack_hwm_bytes`), I2C error isolation; MinGW GCC `-std=gnu11 -Wall -Wextra -Werror` |
| **Contracts + Scheduling Host** | `tests/test_contracts_host.c` | **PASS (exit 0)** *(Phase 15D)* | `bb_sample_msg_t` (`48 B`), sensor IDs (`1/2/3`), `bb_sched_*`, `bb_storage_writer_*`; MinGW GCC `-std=gnu11 -Wall -Wextra -Werror` |
| **Storage Host (Fault & Timing)** | `tests/test_blackbox_storage_host.c` | **12/12 PASS (exit 0)** *(Phase 15D)* | 9 baseline + 3 writer fault/timing checks; MinGW GCC `-std=gnu11 -Wall -Wextra -Werror` |
| **MPU6050 I2C + Acq Host** | `tests/test_mpu6050_i2c_host.c` | **7/7 PASS (exit 0)** *(Phase 15C)* | Strict `WHO_AM_I == 0x68`, bounded `io_timeout_ms <= 10 ms`, queue-drop & stats |
| **BMI160 SPI + Acq Host** | `tests/test_bmi160_spi_host.c` | **12/12 PASS (exit 0)** *(Phase 15C)* | `>= 12 ms` ODR settle + `STATUS` DRDY polling, `bb_bmi160_acq_*` |
| **BMI160 Core->Storage E2E** | `tests/test_bmi160_e2e_host.c` | **PASS (count=5, exit 0)** *(Phase 15C)* | `BB_SENSOR_BMI160_SPI=3` + `BB_SENSOR_ADXL345_SPI=2` backward-compat |
| **ESP-IDF v5.4.4 Native Build** | `idf.py -B C:\tmp\bb_p15d_prop -DCMAKE_C_FLAGS="-DBB_PROFILE_TRIALDY_PROPOSED=1" build` | **PASS (exit 0)** *(Phase 15D)* | Binary `929,904 B` (`total_size 929,788 B`), `DIRAM 201,255 B / 341,760 B` (`58.89%`), `IRAM 16,383 / 16,384 B` (`99.99%`), `diram_text 81,447 B`, `0` project warnings, `0` toolchain warnings; `BB_PROFILE_TRIALDY_PROPOSED=1` verified in `compile_commands.json`; **UNVERIFIED ON HARDWARE** |
| **Core & LwRB** | `components/blackbox_core/tests/` | **PASS** *(Phase 12D)* | `blackbox_core` tidak diubah |
| **Hardware Fisik & FreeRTOS Runtime** | — | **UNVERIFIED** | Belum ada flashing, uji fisik OLED/SoftAP, atau pengukuran WCET/heap/stack HWM fisik |
