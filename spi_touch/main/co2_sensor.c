#include "co2_sensor.h"

#include <stdbool.h>
#include <stddef.h>

#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

static const char *TAG = "co2_sensor";
static uart_port_t s_uart_num = UART_NUM_1;
static bool s_initialized = false;
static const size_t CO2_FRAME_LEN = 16;

esp_err_t co2_sensor_init(uart_port_t uart_num, gpio_num_t rx_pin)
{
    uart_config_t uart_config = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    s_uart_num = uart_num;

    if (uart_is_driver_installed(s_uart_num)) {
        ESP_RETURN_ON_ERROR(uart_driver_delete(s_uart_num), TAG, "cleanup old uart failed");
    }
    ESP_RETURN_ON_ERROR(uart_param_config(s_uart_num, &uart_config), TAG, "uart param config failed");
    ESP_RETURN_ON_ERROR(uart_set_pin(s_uart_num, UART_PIN_NO_CHANGE, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE),
                        TAG, "uart set pin failed");
    ESP_RETURN_ON_ERROR(uart_driver_install(s_uart_num, 256, 0, 0, NULL, 0), TAG, "uart driver install failed");
    ESP_RETURN_ON_ERROR(uart_flush_input(s_uart_num), TAG, "uart flush input failed");

    s_initialized = true;
    ESP_LOGI(TAG, "CO2 sensor initialized on UART%d RX=GPIO%d (receive only)",
             (int)s_uart_num, rx_pin);
    return ESP_OK;
}

esp_err_t co2_sensor_read(uint16_t *co2_ppm, int timeout_ms)
{
    uint8_t frame[16] = {0};
    int64_t start_us = 0;
    size_t count = 0;

    ESP_RETURN_ON_FALSE(co2_ppm != NULL, ESP_ERR_INVALID_ARG, TAG, "co2_ppm is null");
    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE, TAG, "co2 sensor not initialized");

    start_us = esp_timer_get_time();

    while ((esp_timer_get_time() - start_us) < ((int64_t)timeout_ms * 1000)) {
        uint8_t ch = 0;
        int len = uart_read_bytes(s_uart_num, &ch, 1, pdMS_TO_TICKS(20));

        if (len <= 0) {
            continue;
        }

        if (count == 0) {
            if (ch != 0xFE) {
                continue;
            }
            frame[count++] = ch;
            continue;
        }

        frame[count++] = ch;
        if (count < CO2_FRAME_LEN) {
            continue;
        }

        uint8_t checksum = 0;
        for (size_t i = 0; i < CO2_FRAME_LEN - 1; i++) {
            checksum = (uint8_t)(checksum + frame[i]);
        }

        if (frame[CO2_FRAME_LEN - 1] == checksum) {
            *co2_ppm = ((uint16_t)frame[7] << 8) | frame[8];
            return ESP_OK;
        }

        count = 0;
    }

    return ESP_ERR_TIMEOUT;
}
