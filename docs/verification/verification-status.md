# Status Verifikasi Kanonis (Phase 15C)

| Suite / Target | Perintah / Lokasi | Hasil | Catatan |
|---|---|---|---|
| **MPU6050 I2C + Acq Host** | `tests/test_mpu6050_i2c_host.c` | **7/7 PASS (exit 0)** *(Phase 15C)* | Strict `WHO_AM_I == 0x68` (rejects `0x75`/`0x71`), bounded `io_timeout_ms <= 10 ms`, valid/fault `bb_sample_msg_t`, queue-drop & stats; MinGW GCC `-std=gnu11 -Wall -Wextra -Werror` |
| **BMI160 SPI + Acq Host** | `tests/test_bmi160_spi_host.c` | **12/12 PASS (exit 0)** *(Phase 15C)* | `>= 12 ms` ODR settle + `STATUS` DRDY polling & timeout rollback, zero-axis/stationary gyro acceptance, `bb_bmi160_acq_*` step/drop/stats; MinGW GCC `-std=gnu11 -Wall -Wextra -Werror` |
| **Contracts + Scheduling Host** | `tests/test_contracts_host.c` | **PASS (exit 0)** *(Phase 15C)* | `bb_sample_msg_t` (`48 B`), sensor IDs (`1/2/3`), `bb_sched_ms_to_ticks`, `bb_sched_compute_first_wake`, `bb_sched_advance_on_overrun`, `bb_storage_writer_*` |
| **BMI160 Core->Storage E2E** | `tests/test_bmi160_e2e_host.c` | **PASS (count=5, exit 0)** *(Phase 15C)* | `BB_SENSOR_BMI160_SPI=3` + `BB_SENSOR_ADXL345_SPI=2` backward-compat |
| **Storage Host (Fault & Timing)** | `tests/test_blackbox_storage_host.c` | **12/12 PASS** *(Phase 15B)* | 9 baseline + 3 writer fault/timing checks |
| **Interface, OLED & Lease Host** | `tests/test_blackbox_interface_host.c`, `tests/test_oled_ssd1306_host.c` | **10/10 + 5/5 PASS** *(Phase 15B)* | SoftAP/HTTP + SSD1306 host mocks |
| **ESP-IDF v5.4.4 Native Build** | `idf.py -B C:\tmp\bb_p15c_prop -DCMAKE_C_FLAGS="-DBB_PROFILE_TRIALDY_PROPOSED=1" build` | **PASS (exit 0)** *(Phase 15C)* | Binary `925,424 B` (`total_size 925,280 B`), `DIRAM 201,183 B / 341,760 B` (`58.87%`), `IRAM 16,383 / 16,384 B` (`99.99%` dedicated IRAM-only before DIRAM spill), `0` project warnings; `bb_mpu6050_acq_*` & `bb_bmi160_acq_*` compiled in `.obj` (`126 B` static RAM each), GC'd from final ELF until Phase 15E; **UNVERIFIED ON HARDWARE** |
| **Core & LwRB** | `components/blackbox_core/tests/` | **PASS** *(Phase 12D)* | `blackbox_core` tidak diubah |
| **Hardware Fisik & FreeRTOS Runtime** | — | **UNVERIFIED** | Belum ada flashing, uji NACK fisik MPU6050, atau pengukuran WCET/stack HWM fisik |
