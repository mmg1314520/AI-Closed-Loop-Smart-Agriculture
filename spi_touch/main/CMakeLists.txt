idf_component_register(SRCS "crop_ai_service.c" "top_cn_font.c" "spi_lcd_touch_example_main.c" "lvgl_demo_ui.c" "dht11.c" "adc_shared.c" "light_sensor.c" "soil_moisture.c" "co2_sensor.c" "wifi_location.c" "weather_service.c" "voice_module.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_adc esp_wifi esp_event esp_netif esp_http_client json nvs_flash mbedtls lwip)
