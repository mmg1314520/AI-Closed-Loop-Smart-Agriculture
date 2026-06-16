#pragma once

#include "driver/gpio.h"
#include "esp_err.h"

typedef struct {
    int raw;
    int voltage_mv;
    int intensity_percent;
} light_sensor_reading_t;

esp_err_t light_sensor_init(gpio_num_t gpio_num);
esp_err_t light_sensor_read(light_sensor_reading_t *reading);
