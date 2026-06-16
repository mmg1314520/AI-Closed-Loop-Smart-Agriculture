#include "soil_moisture.h"

#include <stdbool.h>
#include <stdint.h>

#include "adc_shared.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "esp_log.h"
#include "soc/adc_channel.h"

typedef struct {
    gpio_num_t gpio_num;
    adc_unit_t unit;
    adc_channel_t channel;
} soil_moisture_adc_map_t;

static const char *TAG = "soil_moisture";
static const soil_moisture_adc_map_t s_adc_map[] = {
    {ADC1_CHANNEL_0_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_0},
    {ADC1_CHANNEL_1_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_1},
    {ADC1_CHANNEL_2_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_2},
    {ADC1_CHANNEL_3_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_3},
    {ADC1_CHANNEL_4_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_4},
    {ADC1_CHANNEL_5_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_5},
    {ADC1_CHANNEL_6_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_6},
    {ADC1_CHANNEL_7_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_7},
    {ADC1_CHANNEL_8_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_8},
    {ADC1_CHANNEL_9_GPIO_NUM, ADC_UNIT_1, ADC_CHANNEL_9},
    {ADC2_CHANNEL_0_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_0},
    {ADC2_CHANNEL_1_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_1},
    {ADC2_CHANNEL_2_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_2},
    {ADC2_CHANNEL_3_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_3},
    {ADC2_CHANNEL_4_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_4},
    {ADC2_CHANNEL_5_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_5},
    {ADC2_CHANNEL_6_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_6},
    {ADC2_CHANNEL_7_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_7},
    {ADC2_CHANNEL_8_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_8},
    {ADC2_CHANNEL_9_GPIO_NUM, ADC_UNIT_2, ADC_CHANNEL_9},
};

static adc_oneshot_unit_handle_t s_adc_handle = NULL;
static adc_cali_handle_t s_adc_cali_handle = NULL;
static adc_unit_t s_adc_unit = ADC_UNIT_1;
static adc_channel_t s_adc_channel = ADC_CHANNEL_0;
static gpio_num_t s_adc_gpio = GPIO_NUM_NC;
static bool s_adc_calibrated = false;

static const soil_moisture_adc_map_t *soil_moisture_find_map(gpio_num_t gpio_num)
{
    for (size_t i = 0; i < sizeof(s_adc_map) / sizeof(s_adc_map[0]); i++) {
        if (s_adc_map[i].gpio_num == gpio_num) {
            return &s_adc_map[i];
        }
    }
    return NULL;
}

static bool soil_moisture_try_init_calibration(adc_unit_t unit,
                                               adc_channel_t channel,
                                               adc_atten_t atten,
                                               adc_cali_handle_t *out_handle)
{
    adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = unit,
        .chan = channel,
        .atten = atten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    if (adc_cali_create_scheme_curve_fitting(&cali_config, out_handle) == ESP_OK) {
        return true;
    }

    return false;
}

esp_err_t soil_moisture_init(gpio_num_t gpio_num)
{
    const soil_moisture_adc_map_t *adc_map = soil_moisture_find_map(gpio_num);
    adc_oneshot_chan_cfg_t chan_config = {0};

    ESP_RETURN_ON_FALSE(adc_map != NULL, ESP_ERR_NOT_SUPPORTED, TAG,
                        "GPIO%d does not support ADC on ESP32-S3", gpio_num);

    if (s_adc_handle != NULL && s_adc_gpio == gpio_num) {
        return ESP_OK;
    }

    if (s_adc_handle != NULL && s_adc_gpio != gpio_num) {
        s_adc_handle = NULL;
        s_adc_gpio = GPIO_NUM_NC;
    }

    s_adc_unit = adc_map->unit;
    s_adc_channel = adc_map->channel;
    s_adc_gpio = gpio_num;

    ESP_RETURN_ON_ERROR(adc_shared_get_handle(s_adc_unit, &s_adc_handle), TAG, "get shared ADC handle failed");

    chan_config.bitwidth = ADC_BITWIDTH_DEFAULT;
    chan_config.atten = ADC_ATTEN_DB_12;
    ESP_RETURN_ON_ERROR(adc_oneshot_config_channel(s_adc_handle, s_adc_channel, &chan_config),
                        TAG, "config ADC channel failed");

    s_adc_calibrated = soil_moisture_try_init_calibration(s_adc_unit,
                                                          s_adc_channel,
                                                          chan_config.atten,
                                                          &s_adc_cali_handle);

    ESP_LOGI(TAG, "Soil moisture initialized on GPIO%d (ADC%d CH%d)%s",
             s_adc_gpio,
             (int)s_adc_unit + 1,
             (int)s_adc_channel,
             s_adc_calibrated ? ", calibrated" : "");

    return ESP_OK;
}

esp_err_t soil_moisture_read(soil_moisture_reading_t *reading)
{
    int raw = 0;
    int voltage_mv = 0;

    ESP_RETURN_ON_FALSE(reading != NULL, ESP_ERR_INVALID_ARG, TAG, "reading is null");
    ESP_RETURN_ON_FALSE(s_adc_handle != NULL, ESP_ERR_INVALID_STATE, TAG, "soil moisture not initialized");

    ESP_RETURN_ON_ERROR(adc_oneshot_read(s_adc_handle, s_adc_channel, &raw), TAG, "ADC read failed");

    if (s_adc_calibrated) {
        ESP_RETURN_ON_ERROR(adc_cali_raw_to_voltage(s_adc_cali_handle, raw, &voltage_mv),
                            TAG, "ADC calibration failed");
    } else {
        voltage_mv = (raw * 3300) / 4095;
    }

    if (raw < 0) {
        raw = 0;
    } else if (raw > 4095) {
        raw = 4095;
    }

    reading->raw = raw;
    reading->voltage_mv = voltage_mv;
    reading->moisture_percent = 100 - ((raw * 100) / 4095);

    return ESP_OK;
}
