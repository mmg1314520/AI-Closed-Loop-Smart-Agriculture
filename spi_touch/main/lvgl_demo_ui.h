#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

typedef enum {
    EXAMPLE_CONTROL_PUMP = 0,
    EXAMPLE_CONTROL_FAN,
    EXAMPLE_CONTROL_BUZZER,
    EXAMPLE_CONTROL_WINDOW,
    EXAMPLE_CONTROL_PEST_LAMP,
} example_control_id_t;

typedef void (*example_control_change_cb_t)(example_control_id_t control_id, uint8_t state);

void example_lvgl_demo_ui(lv_disp_t *disp);
void example_lvgl_set_control_change_callback(example_control_change_cb_t callback);
bool example_lvgl_is_auto_mode(void);
void example_lvgl_set_auto_mode(bool auto_mode);
void example_lvgl_set_control_state(example_control_id_t control_id, uint8_t state);
void example_lvgl_set_dht11(int temperature_c, int humidity_percent, bool valid);
void example_lvgl_set_light(int intensity_percent, bool valid);
void example_lvgl_set_soil_moisture(int moisture_percent, bool valid);
void example_lvgl_set_co2(uint16_t co2_ppm, bool valid);
void example_lvgl_set_location(const char *location, const char *detail, bool valid);
void example_lvgl_set_weather(const char *weather);
void example_lvgl_set_crop_advice(const char *text);
void example_lvgl_set_control_advice(const char *text);
