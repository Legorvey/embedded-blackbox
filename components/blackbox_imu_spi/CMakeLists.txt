idf_component_register(
    SRCS "blackbox_imu_spi.c" "bb_bmi160_spi.c" "bb_bmi160_acq.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_spi esp_driver_gpio esp_timer blackbox_contracts
    PRIV_REQUIRES freertos log esp_common
)
