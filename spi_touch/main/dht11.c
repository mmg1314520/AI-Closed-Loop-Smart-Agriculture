#include "dht11.h"

#include <stdint.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/rmt_rx.h"
#include "esp_log.h"
#include "esp32s3/rom/ets_sys.h"

#define TAG "DHT11"

static gpio_num_t s_dht11_pin = GPIO_NUM_NC;
static rmt_channel_handle_t s_rx_chan_handle = NULL;
static QueueHandle_t s_rx_receive_queue = NULL;

static bool dht11_rmt_rx_done_callback(rmt_channel_handle_t channel,
                                       const rmt_rx_done_event_data_t *edata,
                                       void *user_data)
{
    BaseType_t high_task_wakeup = pdFALSE;
    QueueHandle_t rx_receive_queue = (QueueHandle_t)user_data;

    xQueueSendFromISR(rx_receive_queue, edata, &high_task_wakeup);
    return high_task_wakeup == pdTRUE;
}

static int dht11_parse_items(rmt_symbol_word_t *item, int item_num, int *humidity, int *temp_x10)
{
    unsigned int rh = 0;
    unsigned int temp = 0;
    unsigned int checksum = 0;

    if (item_num < 41) {
        return 0;
    }

    if (item_num > 41) {
        item++;
    }

    for (int i = 0; i < 16; i++, item++) {
        uint16_t duration = item->level0 ? item->duration0 : item->duration1;
        rh = (rh << 1) + (duration < 35 ? 0 : 1);
    }

    for (int i = 0; i < 16; i++, item++) {
        uint16_t duration = item->level0 ? item->duration0 : item->duration1;
        temp = (temp << 1) + (duration < 35 ? 0 : 1);
    }

    for (int i = 0; i < 8; i++, item++) {
        uint16_t duration = item->level0 ? item->duration0 : item->duration1;
        checksum = (checksum << 1) + (duration < 35 ? 0 : 1);
    }

    if ((((temp >> 8) + temp + (rh >> 8) + rh) & 0xFF) != checksum) {
        ESP_LOGW(TAG, "Checksum failure temp=0x%04X rh=0x%04X checksum=0x%02X", temp, rh, checksum);
        return 0;
    }

    rh = rh >> 8;
    temp = (temp >> 8) * 10 + (temp & 0xFF);

    if (rh <= 100) {
        *humidity = (int)rh;
    }
    if (temp <= 600) {
        *temp_x10 = (int)temp;
    }

    return 1;
}

esp_err_t dht11_init(gpio_num_t gpio_num)
{
    s_dht11_pin = gpio_num;

    gpio_config_t gpio_cfg = {
        .mode = GPIO_MODE_OUTPUT_OD,
        .pin_bit_mask = 1ULL << gpio_num,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    ESP_ERROR_CHECK(gpio_config(&gpio_cfg));
    gpio_set_level(gpio_num, 1);

    if (s_rx_chan_handle == NULL) {
        rmt_rx_channel_config_t rx_chan_config = {
            .clk_src = RMT_CLK_SRC_APB,
            .resolution_hz = 1000 * 1000,
            .mem_block_symbols = 64,
            .gpio_num = gpio_num,
            .flags.invert_in = false,
            .flags.with_dma = false,
        };

        ESP_ERROR_CHECK(rmt_new_rx_channel(&rx_chan_config, &s_rx_chan_handle));
    }

    if (s_rx_receive_queue == NULL) {
        s_rx_receive_queue = xQueueCreate(20, sizeof(rmt_rx_done_event_data_t));
        if (s_rx_receive_queue == NULL) {
            return ESP_ERR_NO_MEM;
        }
    }

    rmt_rx_event_callbacks_t cbs = {
        .on_recv_done = dht11_rmt_rx_done_callback,
    };
    ESP_ERROR_CHECK(rmt_rx_register_event_callbacks(s_rx_chan_handle, &cbs, s_rx_receive_queue));
    ESP_ERROR_CHECK(rmt_enable(s_rx_chan_handle));

    vTaskDelay(pdMS_TO_TICKS(1200));
    return ESP_OK;
}

esp_err_t dht11_read(gpio_num_t gpio_num, int *temperature_c, int *humidity_percent)
{
    if (temperature_c == NULL || humidity_percent == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_rx_chan_handle == NULL || s_rx_receive_queue == NULL || s_dht11_pin != gpio_num) {
        return ESP_ERR_INVALID_STATE;
    }

    int temp_x10 = 0;
    int humidity = 0;

    gpio_set_direction(gpio_num, GPIO_MODE_OUTPUT);
    gpio_set_level(gpio_num, 1);
    ets_delay_us(1000);
    gpio_set_level(gpio_num, 0);
    ets_delay_us(20000);
    gpio_set_level(gpio_num, 1);
    ets_delay_us(20);
    gpio_set_direction(gpio_num, GPIO_MODE_INPUT);
    gpio_set_pull_mode(gpio_num, GPIO_PULLUP_ONLY);

    rmt_receive_config_t receive_config = {
        .signal_range_min_ns = 100,
        .signal_range_max_ns = 1000 * 1000,
    };

    static rmt_symbol_word_t raw_symbols[128];
    static rmt_rx_done_event_data_t rx_data;

    while (xQueueReceive(s_rx_receive_queue, &rx_data, 0) == pdPASS) {
    }

    esp_err_t ret = rmt_receive(s_rx_chan_handle, raw_symbols, sizeof(raw_symbols), &receive_config);
    if (ret != ESP_OK) {
        return ret;
    }

    if (xQueueReceive(s_rx_receive_queue, &rx_data, pdMS_TO_TICKS(1000)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }

    if (!dht11_parse_items(rx_data.received_symbols, (int)rx_data.num_symbols, &humidity, &temp_x10)) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    *temperature_c = temp_x10 / 10;
    *humidity_percent = humidity;
    return ESP_OK;
}
