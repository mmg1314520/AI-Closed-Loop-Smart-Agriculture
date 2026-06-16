#include "adc_shared.h"

#include "esp_check.h"

static adc_oneshot_unit_handle_t s_adc1_handle = NULL;
static adc_oneshot_unit_handle_t s_adc2_handle = NULL;

esp_err_t adc_shared_get_handle(adc_unit_t unit, adc_oneshot_unit_handle_t *out_handle)
{
    adc_oneshot_unit_init_cfg_t init_config = {0};
    adc_oneshot_unit_handle_t *shared_handle = NULL;

    ESP_RETURN_ON_FALSE(out_handle != NULL, ESP_ERR_INVALID_ARG, "adc_shared", "out_handle is null");

    if (unit == ADC_UNIT_1) {
        shared_handle = &s_adc1_handle;
    } else if (unit == ADC_UNIT_2) {
        shared_handle = &s_adc2_handle;
        init_config.ulp_mode = ADC_ULP_MODE_DISABLE;
    } else {
        return ESP_ERR_INVALID_ARG;
    }

    if (*shared_handle == NULL) {
        init_config.unit_id = unit;
        ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&init_config, shared_handle),
                            "adc_shared", "new ADC unit failed");
    }

    *out_handle = *shared_handle;
    return ESP_OK;
}
