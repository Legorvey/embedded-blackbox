idf_component_register(
    SRCS "blackbox_interface.c" "bb_oled_ssd1306.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_common esp_driver_i2c esp_driver_gpio blackbox_contracts
    PRIV_REQUIRES esp_wifi esp_netif esp_event esp_http_server esp_timer freertos log blackbox_storage
)
