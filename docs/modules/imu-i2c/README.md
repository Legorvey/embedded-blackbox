# Modul `blackbox_imu_i2c` — Driver MPU6050 (I2C)

> **Catatan Historis (*Superseded Architecture*):** Modul ini merupakan bagian dari arsitektur sebelumnya (*Motion Event Black Box*). Untuk arsitektur aktif **DC Power Glitch Blackbox**, peran sensor I2C beralih ke [`../power-i2c/README.md`](../power-i2c/README.md) (INA219). Kode *hardened* ini tetap dipertahankan di workbench lokal sebagai referensi pola `existing_bus` I2C ESP-IDF v5.4.4.

- **Provenance:** Dikirim oleh **Abraham** (`blackbox_imu_sensors/components/blackbox_imu_i2c/`) dan **Dzikra** (`blackbox_imu/` — `.c`/`.h` identik bit-per-bit, `CMakeLists.txt` memakai `REQUIRES driver esp_timer`), di-hardening di `imu_integration_workbench/components/blackbox_imu_i2c/` *(local-only, git-ignored)*. Kepenulisan personal & izin publikasi masih *pending*.
- **Status:** `LEGACY_MOTION_ONLY` / `REQUIRES_AUTHORIZATION` (workbench `HARDENED`: `9/9` host *mocked test* + ELF link ESP-IDF `v5.4.4`; **`UNVERIFIED ON HARDWARE`**).

## API Publik (`blackbox_imu_i2c.h`)

- `esp_err_t bb_mpu6050_init(const bb_mpu6050_config_t *cfg)` â€” Validasi port I2C, pin, clock (`10..400 kHz`), `accel_range`/`gyro_range` (`0..3`), verifikasi `WHO_AM_I == 0x68`, jeda wake-up `35 ms` + settle `10 ms`, konfigurasi `100 Hz` (`DLPF=3`, `SMPLRT_DIV=9`). Mendukung `manage_i2c_bus = false` + `existing_bus`.
- `esp_err_t bb_mpu6050_deinit(void)` â€” Melepas device (dan bus bila milik driver) dengan rollback bersih.
- `esp_err_t bb_mpu6050_read_sample(bb_mpu6050_sample_t *out_sample)` â€” Burst read 14 byte (akselerometer, suhu, giroskop), menolak timestamp negatif, mengembalikan `mg`, `mdps`, dan `temp_c_x100`.
- `esp_err_t bb_mpu6050_self_test(void)` â€” Memverifikasi `WHO_AM_I == 0x68` dan pembacaan dasar.

## Keterbatasan & Integrasi

- Jika berbagi `I2C_NUM_0` dengan OLED opsional (`bb_oled_ssd1306`), salah satu harus membuat bus dan yang lain memakai `existing_bus`, serta diperlukan sinkronisasi akses jika dipanggil dari task berbeda.
- Tidak kompatibel dengan MPU9250 (`WHO_AM_I = 0x71`) tanpa modifikasi driver.
