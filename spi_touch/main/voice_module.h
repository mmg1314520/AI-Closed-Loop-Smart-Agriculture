#pragma once

#include <stdint.h>
#include <stddef.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_err.h"

esp_err_t voice_module_init(uart_port_t uart_num, gpio_num_t tx_pin, gpio_num_t rx_pin);
esp_err_t voice_module_broadcast_id(uint8_t broadcast_id);
esp_err_t voice_module_send_raw_frame(const uint8_t *frame, size_t frame_len);
int voice_module_read_bytes(uint8_t *buffer, size_t buffer_size, int timeout_ms);
