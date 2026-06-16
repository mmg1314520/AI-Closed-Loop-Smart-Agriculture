#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "esp_err.h"

typedef struct {
    const char *crop_name;
    const char *location;
    const char *weather;
    int temperature_c;
    int humidity_percent;
    int co2_ppm;
    int light_percent;
    int soil_moisture_percent;
    bool has_temperature;
    bool has_humidity;
    bool has_co2;
    bool has_light;
    bool has_soil_moisture;
} crop_ai_input_t;

typedef struct {
    bool valid;
    bool suggest_pump_on;
    bool suggest_fan_on;
    bool suggest_pest_lamp_on;
    char summary[48];
    char status[192];
    char control_advice[192];
    char risk[16];
} crop_ai_result_t;

esp_err_t crop_ai_service_analyze(const crop_ai_input_t *input, crop_ai_result_t *result);
