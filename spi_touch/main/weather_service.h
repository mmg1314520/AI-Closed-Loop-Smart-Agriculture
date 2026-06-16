#pragma once

#include <stddef.h>

#include "esp_err.h"

esp_err_t weather_service_fetch(double latitude,
                                double longitude,
                                char *weather_text,
                                size_t weather_text_size);
