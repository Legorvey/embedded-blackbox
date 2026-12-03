#ifndef MOCK_ESP_NETIF_H
#define MOCK_ESP_NETIF_H

#include "esp_err.h"

typedef struct mock_esp_netif esp_netif_t;

esp_err_t esp_netif_init(void);
esp_err_t esp_netif_deinit(void);
esp_netif_t *esp_netif_create_default_wifi_ap(void);
void esp_netif_destroy_default_wifi(void *esp_netif);

#endif /* MOCK_ESP_NETIF_H */
