idf_component_register(
    SRCS "blackbox_storage.c" "blackbox_storage_writer.c"
    INCLUDE_DIRS "include"
    REQUIRES blackbox_contracts esp_driver_sdspi esp_driver_spi esp_driver_gpio
    PRIV_REQUIRES fatfs sdmmc vfs log freertos esp_timer
)
