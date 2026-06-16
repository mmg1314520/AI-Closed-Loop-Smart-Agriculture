#pragma once

#include "driver/gpio.h"
#include "esp_err.h"

esp_err_t dht11_init(gpio_num_t gpio_num);
esp_err_t dht11_read(gpio_num_t gpio_num, int *temperature_c, int *humidity_percent);
