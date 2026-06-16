#pragma once

#include <stdint.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_err.h"

esp_err_t co2_sensor_init(uart_port_t uart_num, gpio_num_t rx_pin);
esp_err_t co2_sensor_read(uint16_t *co2_ppm, int timeout_ms);
