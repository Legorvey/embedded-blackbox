idf_component_register(
    SRCS "blackbox_imu_i2c.c" "bb_mpu6050_acq.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_i2c esp_driver_gpio esp_timer blackbox_contracts
    PRIV_REQUIRES freertos log
)
