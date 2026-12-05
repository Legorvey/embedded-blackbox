# `blackbox_imu_spi` — BMI160 SPI3 Driver

## Responsibility
Provides the native 4-wire SPI driver for the Bosch **BMI160** 6-axis IMU on `SPI3_HOST` (Mode 0, 2 MHz), outputting acceleration in milli-g (`mg`) and angular rate in milli-degrees per second (`mdps`). Also retains legacy ADXL345 compatibility definitions.

## Source & Header Files
- Public headers: `include/blackbox_imu_spi.h`, `include/bmi160_reg.h`
- Implementation: `blackbox_imu_spi.c`
- Build manifest: `CMakeLists.txt`

## Public API & Contract
- `bmi160_spi_init(const bmi160_spi_config_t *cfg)`: Initializes `SPI3_HOST` (`GPIO 5` MOSI, `GPIO 7` MISO, `GPIO 6` SCLK, `GPIO 4` CS), performs soft reset, verifies `CHIP_ID` (`0xD1`), and configures accelerometer/gyroscope power modes and ODR.
- `bmi160_spi_read_sample(bmi160_sample_t *out)`: Performs burst SPI read of gyro and accel registers and converts to `int32_t` `mg` and `mdps`.
- `bmi160_spi_deinit(void)`: Releases SPI device and bus resources.

## Dependencies
- ESP-IDF `driver/spi_master` (`SPI3_HOST`).
- Hardware: Bosch BMI160 4-wire SPI module (3.3 V).

## Error Handling
- Returns `esp_err_t` (`ESP_ERR_INVALID_ARG`, `ESP_ERR_NOT_FOUND` on `CHIP_ID` mismatch, or SPI transfer errors).
- `app_bmi_task` in `main/` marks the sensor offline if no valid sample arrives within `BB_IMU_FAULT_TIMEOUT_US` (500 ms).

## Testing
Run the host mock tests via the relocated runner:
```powershell
powershell -ExecutionPolicy Bypass -File support\testing\host\run_tests.ps1
```
Host test sources: `support/testing/host/test_bmi160_spi_host.c`, `support/testing/host/test_bmi160_e2e_host.c`.

## Ownership
- **Primary Owner:** Abraham Ketaren
- **Integration:** Trialdy Yudis Putra (`main/app_bmi_task.c`)
