# Kontrak Data Antar-Modul (*Data Contracts*)

Seluruh tipe data di bawah diverifikasi langsung dari berkas `.h` aktual di repositori dan *workbench*.

## 1. Sampel Sensor Sumber (`imu_integration_workbench`)

| Struct | Sumber | Field Utama | Satuan |
|---|---|---|---|
| `bb_adxl345_sample_t` | `blackbox_imu_spi.h` | `int64_t timestamp_us`, `int32_t accel_x_mg, accel_y_mg, accel_z_mg` | `us`, **milli-g (`mg`)** |
| `bb_mpu6050_sample_t` | `blackbox_imu_i2c.h` | `int64_t timestamp_us`, `int32_t accel_*_mg`, `int32_t gyro_*_mdps`, `int16_t temp_c_x100` | `us`, **`mg`**, **`mdps`**, `0.01 °C` |

> **Catatan Konversi untuk `blackbox_core`:** Driver IMU menolak `timestamp_us < 0`; Core mengonversi `int64_t` ke `uint64_t` dan mengabaikan `temp_c_x100` karena skema `CSV v1` tidak memiliki kolom suhu. Untuk ADXL345, `gyro_x/y/z_mdps` diisi `0`.

## 2. Kontrak Penyimpanan (`blackbox_storage.h`)

- **`bb_sensor_id_t`:** `BB_SENSOR_MPU6050_I2C = 1`, `BB_SENSOR_ADXL345_SPI = 2` *(provisional)*.
- **`bb_storage_sample_t`:**
  - `uint64_t timestamp_us`
  - `uint8_t sensor_id`
  - `int32_t offset_ms` (`< 0` pre-event, `0` trigger, `> 0` post-event)
  - `int32_t accel_x_mg, accel_y_mg, accel_z_mg`
  - `int32_t gyro_x_mdps, gyro_y_mdps, gyro_z_mdps`
- **`bb_event_record_t`:**
  - `format_version` (`1U`), `sample_rate_hz`, `event_id` (`1..0x0FFFFFFF`), `trigger_timestamp_us`, `flags` (`bb_event_flags_t`), `pre_event_samples`, `post_event_samples`, `sample_count` (`1..2048U`), `const bb_storage_sample_t *samples`.
- **Skema CSV v1:** 8 baris header `# `, baris nama kolom (`sample_idx,timestamp_us,offset_ms,sensor,ax_mg,ay_mg,az_mg,gx_mdps,gy_mdps,gz_mdps`), baris sampel, dan footer `# END_EVENT,count=<N>,crc32=0x<8-HEX>`.
- **CRC-32:** IEEE 802.3 (`0xEDB88320`) dihitung atas representasi *little-endian* 37 byte per sampel (9 field `bb_storage_sample_t`).

## 3. Kontrak Status ke Interface (`blackbox_interface.h`)

```c
typedef struct {
    bb_sys_state_t state;
    bool imu_i2c_ok;
    bool imu_spi_ok;
    bool sd_ok;
    uint32_t event_count;
    bool ap_active;
    uint8_t connected_clients;
} bb_interface_status_t;
```

Core memperbarui status ini melalui `bb_interface_update_status(&status)` yang dilindungi spinlock internal `portMUX_TYPE`.
