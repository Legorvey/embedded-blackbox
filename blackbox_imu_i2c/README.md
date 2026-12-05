# `blackbox_imu_i2c` — MPU6050 I2C0 Driver

## Responsibility
Provides the ESP-IDF I2C master driver for the GY-521 **MPU6050** 6-axis IMU on `I2C_NUM_0`, outputting acceleration in milli-g (`mg`) and angular rate in milli-degrees per second (`mdps`).

## Source & Header Files
- Public header: `include/blackbox_imu_i2c.h`
- Implementation: `blackbox_imu_i2c.c`
- Build manifest: `CMakeLists.txt`

## Public API & Contract
- `mpu6050_init(const mpu6050_config_t *cfg)`: Initializes `I2C_NUM_0` (100 kHz, default `GPIO 17` SDA / `GPIO 18` SCL, address `0x68`), verifies `WHO_AM_I` (`0x68` or `0x70..0x75`), and configures accelerometer/gyroscope ranges.
- `mpu6050_read_sample(mpu6050_sample_t *out)`: Reads raw 14-byte burst registers and converts them to `int32_t` `mg` and `mdps`.
- `mpu6050_deinit(void)`: Releases the I2C device and bus handles.

## Dependencies
- ESP-IDF `driver/i2c_master` (`I2C_NUM_0`).
- Hardware: GY-521 MPU6050 (3.3 V, `AD0 = GND`).

## Error Handling
- Returns `esp_err_t` (`ESP_ERR_INVALID_ARG`, `ESP_ERR_NOT_FOUND` on `WHO_AM_I` mismatch, or I2C bus timeout errors).
- `app_mpu_task` in `main/` marks the sensor offline if no valid sample is received within `BB_IMU_FAULT_TIMEOUT_US` (500 ms).

## Testing
Run the host mock test via the relocated runner:
```powershell
powershell -ExecutionPolicy Bypass -File support\testing\host\run_tests.ps1
```
Host test source: `support/testing/host/test_mpu6050_i2c_host.c`.

## Ownership
- **Primary Owner:** Dzikra Zaidan Zahran
- **Integration:** Trialdy Yudis Putra (`main/app_mpu_task.c`)
