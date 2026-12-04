# Modul `blackbox_imu_spi` — Driver BMI160 / ADXL345 & Task Akuisisi (SPI)

- **Provenance:** Driver dasar `blackbox_imu_spi` dikirim oleh **Abraham** (`blackbox_imu_sensors/components/blackbox_imu_spi/`), diikuti driver bersih `bb_bmi160_spi.c` dan task akuisisi periodik `bb_bmi160_acq.c` sesuai kepemilikan modul **Abraham** pada arsitektur *five-owner* (`Core 1, Prio 9, 3072 B, 100 Hz, +5 ms` fase). Kepenulisan/izin publikasi sumber asli kontributor masih *pending*.
- **Status:** `PROVISIONAL_FIVE_OWNER_READY` (Phase 15C: `12/12` host *mocked test* + Core->Storage E2E PASS + ESP-IDF `v5.4.4` `esp32s3` compile/link PASS; **`UNVERIFIED ON HARDWARE`**).

## API Publik

### Driver BMI160 (`bb_bmi160_spi.h`)

- `esp_err_t bb_bmi160_init(const bb_bmi160_config_t *cfg)` — Inisialisasi `SPI3_HOST` Mode 0 (`2 MHz`), buffer statis 4-byte aligned, soft-reset, verifikasi `CHIP_ID == 0xD1` & `PMU_STATUS` normal, jeda settle `>= 12 ms` (`BB_BMI160_ODR_SETTLE_MS`), lalu polling terikat register `STATUS (0x1B)` (`DRDY_ACC | DRDY_GYR`, timeout `50 ms`) dengan rollback penuh bila gagal.
- `esp_err_t bb_bmi160_deinit(void)` — Suspend accel/gyro, lepas device & bus SPI jika dimiliki.
- `esp_err_t bb_bmi160_read_sample(bb_bmi160_sample_t *out_sample)` — Burst read 12 byte (`0x0C..0x17`) dengan skala signed `mg` dan `mdps`. Tidak pernah menolak nilai sumbu `0` atau gyro stasioner `(0,0,0)`.
- `esp_err_t bb_bmi160_self_test(void)` — Verifikasi `CHIP_ID`, `PMU_STATUS`, dan 1 pembacaan sampel.
- `bool bb_bmi160_is_initialized(void)` / `esp_err_t bb_bmi160_wait_data_ready(uint32_t timeout_ms)` — Status inisialisasi & pemeriksaan kesiapan data berbasis register `STATUS`.

### Acquisition Task (`bb_bmi160_acq.h`)

- `esp_err_t bb_bmi160_acq_start(const bb_imu_acq_task_config_t *cfg)` — Menjalankan task `bmi_acq` (Core 1, Prio 9, stack `3072 B`, `100 Hz`, fase `+5 ms` dari `bb_sched_epoch_t` bersama) via `xTaskDelayUntil()` dan resinkronisasi overrun (`bb_sched_advance_on_overrun`).
- `bool bb_bmi160_acq_is_running(void)` / `esp_err_t bb_bmi160_acq_get_stats(bb_imu_acq_stats_t *out_stats)` — Status task & telemetri *thread-safe* (`read_attempts`, `read_ok`, `samples_sent`, `queue_drops`, `read_errors`, `max_read_us`, `missed_deadlines`, `stack_hwm_bytes`).
- `bb_bmi160_acq_build_sample_msg(...)` / `bb_bmi160_acq_step(...)` — Membentuk `bb_sample_msg_t` (`48 B`, `BB_SENSOR_1`, Storage ID `3`) dan mengirim non-blocking (`xQueueSend(..., 0)`).

### Driver Legacy ADXL345 (`blackbox_imu_spi.h`)

- `bb_adxl345_init` / `bb_adxl345_deinit` / `bb_adxl345_read_sample` / `bb_adxl345_self_test` dipertahankan untuk kompatibilitas balik `BB_SPI_BACKEND_ADXL345` dan Storage ID `2`.

## Batasan & Aktivasi

- Task `bmi_acq` belum di-spawn di `main/main.c` hingga Phase 15E (`core_fsm_task` + `q_samples`), sehingga hanya ada satu pemilik bus `SPI3_HOST` (`capture_core_task`).
