#ifndef MOCK_DRIVER_GPIO_H
#define MOCK_DRIVER_GPIO_H

#include <stdint.h>
#include "esp_err.h"

typedef int gpio_num_t;

#define GPIO_NUM_NC (-1)
#define GPIO_NUM_1  1
#define GPIO_NUM_2  2
#define GPIO_NUM_8  8
#define GPIO_NUM_9  9

typedef enum {
    GPIO_MODE_INPUT = 1,
    GPIO_MODE_OUTPUT = 2
} gpio_mode_t;

#define GPIO_IS_VALID_OUTPUT_GPIO(gpio_num) \
    ((gpio_num) >= 0 && (gpio_num) <= 48 && !((gpio_num) >= 22 && (gpio_num) <= 25))
#define GPIO_IS_VALID_GPIO(gpio_num) GPIO_IS_VALID_OUTPUT_GPIO(gpio_num)

esp_err_t gpio_reset_pin(gpio_num_t gpio_num);
esp_err_t gpio_set_direction(gpio_num_t gpio_num, gpio_mode_t mode);
esp_err_t gpio_set_level(gpio_num_t gpio_num, uint32_t level);

#endif /* MOCK_DRIVER_GPIO_H */
