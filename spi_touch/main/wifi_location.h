#pragma once

#include <stddef.h>
#include <stdbool.h>

#include "esp_err.h"

typedef struct {
    bool valid;
    bool has_coordinates;
    double latitude;
    double longitude;
    char location[48];
    char detail[96];
} wifi_location_info_t;

esp_err_t wifi_location_init(void);
esp_err_t wifi_location_wait_connected(int timeout_ms);
esp_err_t wifi_location_fetch(wifi_location_info_t *info);
void wifi_location_get_date_text(char *buffer, size_t buffer_size);
const char *wifi_location_get_last_error_text(void);
