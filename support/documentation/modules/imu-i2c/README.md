# Modul `blackbox_imu_i2c` — Driver MPU6050 & Task Akuisisi (I2C)

- **Provenance:** Driver dasar dikirim oleh **Abraham** dan **Dzikra** (`blackbox_imu_sensors/`, `blackbox_imu/`); task akuisisi periodik (`bb_mpu6050_acq.c`) mengikuti kepemilikan modul **Dzikra** pada arsitektur *five-owner* (`Core 1, Prio 8, 3072 B, 100 Hz`). Kepenulisan personal & izin publikasi sumber kontributor masih *pending*.
- **Status:** `PROVISIONAL_FIVE_OWNER_READY` (Phase 15C: `7/7` host *mocked test* PASS + ESP-IDF `v5.4.4` `esp32s3` compile/link PASS; **`UNVERIFIED ON HARDWARE`**).

## API Publik

### Driver (`blackbox_imu_i2c.h`)

- `esp_err_t bb_mpu6050_init(const bb_mpu6050_config_t *cfg)` — Validasi port I2C, pin, clock (`10..400 kHz`), `accel_range`/`gyro_range` (`0..3`), `io_timeout_ms` (`0` -> default `10 ms`, maks `100 ms`), verifikasi `WHO_AM_I == 0x68`, jeda wake-up `35 ms` + settle `10 ms`, konfigurasi `100 Hz` (`DLPF=3`, `SMPLRT_DIV=9`). Mendukung `manage_i2c_bus = false` + `existing_bus`.
- `esp_err_t bb_mpu6050_deinit(void)` — Melepas device (dan bus bila milik driver) dengan rollback bersih dan reset timeout ke default.
- `esp_err_t bb_mpu6050_read_sample(bb_mpu6050_sample_t *out_sample)` — Burst read 14 byte (akselerometer, suhu, giroskop) dengan timeout terikat `s_io_timeout_ms`, menolak timestamp negatif, mengembalikan `mg`, `mdps`, dan `temp_c_x100`.
- `esp_err_t bb_mpu6050_self_test(void)` — Memverifikasi `WHO_AM_I == 0x68` dan pembacaan dasar.
- `bool bb_mpu6050_is_initialized(void)` — Status inisialisasi driver.
- `esp_err_t bb_mpu6050_set_io_timeout_ms(uint32_t timeout_ms)` — Mengatur batas timeout I2C (`1..100 ms`).

### Acquisition Task (`bb_mpu6050_acq.h`)

- `esp_err_t bb_mpu6050_acq_start(const bb_imu_acq_task_config_t *cfg)` — Menjalankan task `mpu_acq` (Core 1, Prio 8, stack `3072 B`, `100 Hz`, fase `0 ms` dari `bb_sched_epoch_t` bersama, `io_timeout_ms <= 10 ms`) via `xTaskDelayUntil()` dan resinkronisasi overrun (`bb_sched_advance_on_overrun`). Menolak start ganda (`ESP_ERR_INVALID_STATE`) atau driver belum diinisialisasi.
- `bool bb_mpu6050_acq_is_running(void)` — Status aktif task akuisisi.
- `esp_err_t bb_mpu6050_acq_get_stats(bb_imu_acq_stats_t *out_stats)` — Snapshot *thread-safe* (`read_attempts`, `read_ok`, `samples_sent`, `queue_drops`, `read_errors`, `max_read_us`, `missed_deadlines`, `stack_hwm_bytes`).
- `bb_mpu6050_acq_build_sample_msg(...)` / `bb_mpu6050_acq_step(...)` / `bb_mpu6050_acq_validate_config(...)` — Pembentukan pesan `bb_sample_msg_t` (`48 B`, `BB_SENSOR_0`, Storage ID `1`) dan satu siklus baca + kirim non-blocking (`xQueueSend(..., 0)`). Pembacaan gagal selalu menghasilkan `valid = 0`, `BB_SAMPLE_FLAG_READ_ERR`, dan field pengukuran nol (tidak pernah memakai ulang sampel basi).

## Kebijakan Identitas & Batasan

- **Kebijakan `WHO_AM_I` Provisional:** Driver tetap mewajibkan `WHO_AM_I == 0x68`. Laporan hardware Trialdy mencatat `0x75`; penerimaan varian tidak diperluas secara arbitrer hingga rekonsiliasi sumber upstream selesai.
- **NACK Fisik & Aktivasi:** Pemisahan task tidak mengklaim perbaikan masalah NACK fisik I2C. Task `mpu_acq` belum di-spawn di `main/main.c` hingga Phase 15E (`core_fsm_task`).
