#pragma once

#include "driver/gpio.h"
#include "esp_err.h"

typedef struct {
    int raw;
    int voltage_mv;
    int moisture_percent;
} soil_moisture_reading_t;

esp_err_t soil_moisture_init(gpio_num_t gpio_num);
esp_err_t soil_moisture_read(soil_moisture_reading_t *reading);
