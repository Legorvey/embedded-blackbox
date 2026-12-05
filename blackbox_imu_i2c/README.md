# `blackbox_imu_i2c`

**Primary Owner:** Dzikra

## Purpose
MPU6050 / GY-521 6-axis IMU driver over I2C0 (`100 kHz`, SDA `GPIO 17`, SCL `GPIO 18`) for the ESP32-S3 Motion Event Black Box.

## Source Structure
- `blackbox_imu_i2c.c` — I2C0 initialization, `PWR_MGMT_1=0x80` reset/wake sequence, `WHO_AM_I` (`0x68` and `0x70..0x75` compatible dies), and sample acquisition.
- `include/blackbox_imu_i2c.h` — Public driver API.
- `CMakeLists.txt` — ESP-IDF component registration.

## Integration Responsibilities
- Samples MPU6050 accelerometer/gyroscope data at ~100 Hz on Core 1 (`app_mpu_task`, Priority 8) and pushes `bb_sample_t` records into `blackbox_core`.
