#include "voice_module.h"

#include <stdbool.h>
#include <stddef.h>

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

static const char *TAG = "voice_module";
static uart_port_t s_uart_num = UART_NUM_2;
static bool s_initialized = false;

#define VOICE_FRAME_HEADER_0    0xAA
#define VOICE_FRAME_HEADER_1    0x55
#define VOICE_FRAME_BROADCAST   0xFF
#define VOICE_FRAME_END         0xFB

esp_err_t voice_module_init(uart_port_t uart_num, gpio_num_t tx_pin, gpio_num_t rx_pin)
{
    uart_config_t uart_config = {
        .baud_rate = 115200,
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
    ESP_RETURN_ON_ERROR(uart_set_pin(s_uart_num, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE),
                        TAG, "uart set pin failed");
    ESP_RETURN_ON_ERROR(uart_driver_install(s_uart_num, 256, 0, 0, NULL, 0), TAG, "uart driver install failed");
    ESP_RETURN_ON_ERROR(uart_flush(s_uart_num), TAG, "uart flush failed");

    s_initialized = true;
    ESP_LOGI(TAG, "Voice module initialized on UART%d TX=GPIO%d RX=GPIO%d",
             (int)s_uart_num,
             (int)tx_pin,
             (int)rx_pin);
    return ESP_OK;
}

esp_err_t voice_module_broadcast_id(uint8_t broadcast_id)
{
    const uint8_t frame[5] = {
        VOICE_FRAME_HEADER_0,
        VOICE_FRAME_HEADER_1,
        VOICE_FRAME_BROADCAST,
        broadcast_id,
        VOICE_FRAME_END,
    };

    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE, TAG, "voice module not initialized");

    int written = uart_write_bytes(s_uart_num, frame, sizeof(frame));
    ESP_RETURN_ON_FALSE(written == (int)sizeof(frame), ESP_FAIL, TAG, "uart write failed");

    ESP_LOGI(TAG, "Broadcast voice id=0x%02X", (unsigned int)broadcast_id);
    return uart_wait_tx_done(s_uart_num, pdMS_TO_TICKS(100));
}

esp_err_t voice_module_send_raw_frame(const uint8_t *frame, size_t frame_len)
{
    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE, TAG, "voice module not initialized");
    ESP_RETURN_ON_FALSE(frame != NULL && frame_len > 0, ESP_ERR_INVALID_ARG, TAG, "frame invalid");

    int written = uart_write_bytes(s_uart_num, frame, frame_len);
    ESP_RETURN_ON_FALSE(written == (int)frame_len, ESP_FAIL, TAG, "uart write failed");

    return uart_wait_tx_done(s_uart_num, pdMS_TO_TICKS(100));
}

int voice_module_read_bytes(uint8_t *buffer, size_t buffer_size, int timeout_ms)
{
    if (!s_initialized || buffer == NULL || buffer_size == 0) {
        return -1;
    }

    return uart_read_bytes(s_uart_num,
                           buffer,
                           buffer_size,
                           pdMS_TO_TICKS(timeout_ms < 0 ? 0 : timeout_ms));
}
