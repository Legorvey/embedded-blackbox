# `blackbox_imu_spi`

**Primary Owner:** Abraham

## Purpose
Native BMI160 6-axis IMU driver over SPI3 (`2 MHz`, CS `GPIO 4`) for the ESP32-S3 Motion Event Black Box.

## Source Structure
- `blackbox_imu_spi.c` — SPI3 initialization, BMI160 register configuration, and sample acquisition.
- `include/blackbox_imu_spi.h` — Public driver API.
- `CMakeLists.txt` — ESP-IDF component registration.

## Integration Responsibilities
- Samples BMI160 accelerometer/gyroscope data at ~100 Hz on Core 1 (`app_bmi_task`, Priority 9, +5 ms phase offset) and pushes `bb_sample_t` records into `blackbox_core`.
