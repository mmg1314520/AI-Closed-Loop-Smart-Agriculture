/*
 * SPDX-FileCopyrightText: 2021-2023 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "esp_heap_caps.h"
#include "esp_err.h"
#include "esp_log.h"
#include "cJSON.h"
#include "lvgl.h"
#include "dht11.h"
#include "light_sensor.h"
#include "soil_moisture.h"
#include "co2_sensor.h"
#include "wifi_location.h"
#include "weather_service.h"
#include "crop_ai_service.h"
#include "lvgl_demo_ui.h"
#include "voice_module.h"

#if CONFIG_EXAMPLE_LCD_CONTROLLER_ILI9341
#include "esp_lcd_ili9341.h"
#elif CONFIG_EXAMPLE_LCD_CONTROLLER_GC9A01
#include "esp_lcd_gc9a01.h"
#endif

#if CONFIG_EXAMPLE_LCD_TOUCH_CONTROLLER_STMPE610
#include "esp_lcd_touch_stmpe610.h"
#elif CONFIG_EXAMPLE_LCD_TOUCH_CONTROLLER_XPT2046
#include "esp_lcd_touch_xpt2046.h"
#endif

static const char *TAG = "example";
static const char *TEXT_DATE_SYNCING = "\xE6\x97\xA5\xE6\x9C\x9F\xE5\x90\x8C\xE6\xAD\xA5\xE4\xB8\xAD";
static const char *TEXT_CONNECTING_ROUTER = "\xE8\xBF\x9E\xE6\x8E\xA5\xE8\xB7\xAF\xE7\x94\xB1\xE5\x99\xA8";
static const char *TEXT_NO_WIFI = "\xE6\x9C\xAA\xE9\x85\x8D\xE7\xBD\xAEWiFi";
static const char *TEXT_WAIT_NETWORK = "\xE7\xAD\x89\xE5\xBE\x85\xE7\xBD\x91\xE7\xBB\x9C";
static const char *TEXT_LOCATION_FAILED = "\xE5\xAE\x9A\xE4\xBD\x8D\xE5\xA4\xB1\xE8\xB4\xA5";

#define EXAMPLE_QT_COM_SILENCE_LOGS 1
#if EXAMPLE_QT_COM_SILENCE_LOGS
#define EXAMPLE_LOGI(...) ((void)0)
#define EXAMPLE_LOGW(...) ((void)0)
#else
#define EXAMPLE_LOGI(...) ESP_LOGI(__VA_ARGS__)
#define EXAMPLE_LOGW(...) ESP_LOGW(__VA_ARGS__)
#endif

// Using SPI2 in the example
#define LCD_HOST  SPI2_HOST

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////// Please update the following configuration according to your LCD spec //////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define EXAMPLE_LCD_PIXEL_CLOCK_HZ     (20 * 1000 * 1000)
#define EXAMPLE_LCD_BK_LIGHT_ON_LEVEL  1
#define EXAMPLE_LCD_BK_LIGHT_OFF_LEVEL !EXAMPLE_LCD_BK_LIGHT_ON_LEVEL
#define EXAMPLE_PIN_NUM_SCLK           18
#define EXAMPLE_PIN_NUM_MOSI           19
#define EXAMPLE_PIN_NUM_MISO           21
#define EXAMPLE_PIN_NUM_LCD_DC         5
#define EXAMPLE_PIN_NUM_LCD_RST        3
#define EXAMPLE_PIN_NUM_LCD_CS         4
#define EXAMPLE_PIN_NUM_BK_LIGHT       2
#define EXAMPLE_PIN_NUM_TOUCH_CS       15
#define EXAMPLE_PIN_NUM_DHT11          17
#define EXAMPLE_PIN_NUM_LIGHT_ADC      6
#define EXAMPLE_PIN_NUM_SOIL_ADC       8
#define EXAMPLE_PIN_NUM_CO2_RX         11
#define EXAMPLE_PIN_NUM_VOICE_RX       9
#define EXAMPLE_PIN_NUM_VOICE_TX       10
#define EXAMPLE_PIN_NUM_PUMP           12
#define EXAMPLE_PIN_NUM_PEST_LAMP      13
#define EXAMPLE_PIN_NUM_BUZZER         14
#define EXAMPLE_PIN_NUM_FAN            47
#define EXAMPLE_PIN_NUM_WINDOW_SERVO   48
#define EXAMPLE_CO2_UART_NUM           UART_NUM_1
#define EXAMPLE_VOICE_UART_NUM         UART_NUM_2

#define EXAMPLE_BUZZER_LEDC_MODE          LEDC_LOW_SPEED_MODE
#define EXAMPLE_BUZZER_LEDC_TIMER         LEDC_TIMER_0
#define EXAMPLE_BUZZER_LEDC_CHANNEL       LEDC_CHANNEL_0
#define EXAMPLE_BUZZER_LEDC_DUTY_RES      LEDC_TIMER_10_BIT
#define EXAMPLE_BUZZER_DUTY               900
#define EXAMPLE_BUZZER_LOCUST_FREQ_HZ     4200
#define EXAMPLE_BUZZER_CABBAGE_WORM_FREQ_HZ 2800

#define EXAMPLE_WINDOW_LEDC_MODE          LEDC_LOW_SPEED_MODE
#define EXAMPLE_WINDOW_LEDC_TIMER         LEDC_TIMER_1
#define EXAMPLE_WINDOW_LEDC_CHANNEL       LEDC_CHANNEL_1
#define EXAMPLE_WINDOW_LEDC_DUTY_RES      LEDC_TIMER_14_BIT
#define EXAMPLE_WINDOW_SERVO_FREQ_HZ      50
#define EXAMPLE_WINDOW_SERVO_CLOSED_US    500
#define EXAMPLE_WINDOW_SERVO_HALF_US      1500
#define EXAMPLE_WINDOW_SERVO_FULL_US      2500

// The pixel number in horizontal and vertical
#if CONFIG_EXAMPLE_LCD_CONTROLLER_ILI9341
#define EXAMPLE_LCD_H_RES              240
#define EXAMPLE_LCD_V_RES              320
#elif CONFIG_EXAMPLE_LCD_CONTROLLER_GC9A01
#define EXAMPLE_LCD_H_RES              240
#define EXAMPLE_LCD_V_RES              240
#endif
// Bit number used to represent command and parameter
#define EXAMPLE_LCD_CMD_BITS           8
#define EXAMPLE_LCD_PARAM_BITS         8

/* 鏍规嵁鍥涜瀹炴祴鍊煎仛涓€涓畝鍗曠嚎鎬ф牎鍑嗭紝璁╄Е鎽稿潗鏍囨洿璐磋繎鏁村潡灞忓箷 */
#define EXAMPLE_TOUCH_X_MIN            37
#define EXAMPLE_TOUCH_X_MAX            215
#define EXAMPLE_TOUCH_Y_MIN            28
#define EXAMPLE_TOUCH_Y_MAX            287

#define EXAMPLE_LVGL_TICK_PERIOD_MS    2
#define EXAMPLE_LVGL_TASK_MAX_DELAY_MS 500
#define EXAMPLE_LVGL_TASK_MIN_DELAY_MS 1
#define EXAMPLE_LVGL_TASK_STACK_SIZE   (4 * 1024)
#define EXAMPLE_LVGL_TASK_PRIORITY     2
#define EXAMPLE_DHT11_TASK_STACK_SIZE  (3 * 1024)
#define EXAMPLE_DHT11_TASK_PRIORITY    1
#define EXAMPLE_DHT11_PERIOD_MS        2000
#define EXAMPLE_DHT11_STARTUP_DELAY_MS 3000
#define EXAMPLE_DHT11_RETRY_COUNT      2
#define EXAMPLE_DHT11_STALE_FAILURE_LIMIT 5
#define EXAMPLE_LIGHT_TASK_STACK_SIZE  (3 * 1024)
#define EXAMPLE_LIGHT_TASK_PRIORITY    1
#define EXAMPLE_LIGHT_PERIOD_MS        1000
#define EXAMPLE_SOIL_TASK_STACK_SIZE   (3 * 1024)
#define EXAMPLE_SOIL_TASK_PRIORITY     1
#define EXAMPLE_SOIL_PERIOD_MS         1000
#define EXAMPLE_CO2_TASK_STACK_SIZE    (3 * 1024)
#define EXAMPLE_CO2_TASK_PRIORITY      1
#define EXAMPLE_CO2_READ_TIMEOUT_MS    1200
#define EXAMPLE_CO2_PERIOD_MS          1000
#define EXAMPLE_WIFI_TASK_STACK_SIZE   (6 * 1024)
#define EXAMPLE_WIFI_TASK_PRIORITY     1
#define EXAMPLE_AI_TASK_STACK_SIZE     (12 * 1024)
#define EXAMPLE_AI_TASK_PRIORITY       1
#define EXAMPLE_ENABLE_QT_COM_LINK     1
#define EXAMPLE_QT_LINK_UART_NUM       UART_NUM_0
#define EXAMPLE_QT_LINK_TASK_STACK_SIZE (6 * 1024)
#define EXAMPLE_QT_LINK_TASK_PRIORITY  1
#define EXAMPLE_QT_TELEMETRY_TASK_STACK_SIZE (6 * 1024)
#define EXAMPLE_QT_TELEMETRY_TASK_PRIORITY 1
#define EXAMPLE_QT_TELEMETRY_PERIOD_MS 1000
#define EXAMPLE_VOICE_RX_TASK_STACK_SIZE (4 * 1024)
#define EXAMPLE_VOICE_RX_TASK_PRIORITY  1
#define EXAMPLE_QT_RX_LINE_MAX         512
#define EXAMPLE_QT_IO_TIMEOUT_MS       20
#define EXAMPLE_VOICE_REPLY_GAP_MS     650

#define EXAMPLE_VOICE_CMD_TEMP         0x01
#define EXAMPLE_VOICE_CMD_WEATHER      0x02
#define EXAMPLE_VOICE_CMD_GROWTH       0x03
#define EXAMPLE_VOICE_CMD_ACTION       0x04
#define EXAMPLE_VOICE_CMD_PEST         0x05
#define EXAMPLE_VOICE_CMD_ENV          0x06

#define EXAMPLE_VOICE_ID_TEMP_20       0x20
#define EXAMPLE_VOICE_ID_TEMP_35       0x2F
#define EXAMPLE_VOICE_ID_WEATHER_SUNNY 0x30
#define EXAMPLE_VOICE_ID_WEATHER_CLOUDY 0x31
#define EXAMPLE_VOICE_ID_WEATHER_RAINY 0x32
#define EXAMPLE_VOICE_ID_WEATHER_OVERCAST 0x33
#define EXAMPLE_VOICE_ID_WEATHER_UNKNOWN 0x34
#define EXAMPLE_VOICE_ID_GROWTH_GOOD   0x40
#define EXAMPLE_VOICE_ID_GROWTH_NORMAL 0x41
#define EXAMPLE_VOICE_ID_GROWTH_WEAK   0x42
#define EXAMPLE_VOICE_ID_GROWTH_STABLE 0x43
#define EXAMPLE_VOICE_ID_GROWTH_RISK   0x44
#define EXAMPLE_VOICE_ID_GROWTH_OBSERVE 0x45
#define EXAMPLE_VOICE_ID_ADVICE_WATER  0x50
#define EXAMPLE_VOICE_ID_ADVICE_FAN    0x51
#define EXAMPLE_VOICE_ID_ADVICE_OBSERVE 0x52
#define EXAMPLE_VOICE_ID_ADVICE_PEST   0x53
#define EXAMPLE_VOICE_ID_ADVICE_COOL   0x54
#define EXAMPLE_VOICE_ID_ADVICE_SOIL   0x55
#define EXAMPLE_VOICE_ID_ADVICE_LINKAGE 0x56
#define EXAMPLE_VOICE_ID_ADVICE_KEEP   0x57
#define EXAMPLE_VOICE_ID_ENV_OK        0x60
#define EXAMPLE_VOICE_ID_ENV_SOIL_LOW  0x61
#define EXAMPLE_VOICE_ID_ENV_SOIL_HIGH 0x62
#define EXAMPLE_VOICE_ID_ENV_LIGHT_LOW 0x63
#define EXAMPLE_VOICE_ID_ENV_CO2_HIGH  0x64
#define EXAMPLE_VOICE_ID_ENV_TEMP_HIGH 0x65
#define EXAMPLE_VOICE_ID_ENV_VENT_LOW  0x66
#define EXAMPLE_VOICE_ID_ENV_TOMATO_OK 0x67
#define EXAMPLE_VOICE_ID_PEST_NONE     0x70
#define EXAMPLE_VOICE_ID_PEST_PENDING  0x71
#define EXAMPLE_VOICE_ID_PLANT_HEALTHY 0x72
#define EXAMPLE_VOICE_ID_PLANT_WITHER  0x73
#define EXAMPLE_VOICE_ID_VIDEO_RECHECK 0x74
#define EXAMPLE_VOICE_ID_VIDEO_STABLE  0x75
#define EXAMPLE_VOICE_ID_DATA_UPDATING 0x97

static SemaphoreHandle_t lvgl_mux = NULL;
static SemaphoreHandle_t state_mux = NULL;
static uint32_t s_dht11_consecutive_failures = 0;
static void example_set_pump(bool on);
static void example_set_fan(bool on);
static void example_set_window_state(uint8_t state);
static void example_set_pest_lamp(bool on);
static void example_set_buzzer_mode(uint8_t mode);
static void example_qt_link_task(void *arg);
static void example_qt_telemetry_task(void *arg);
static void example_voice_module_rx_task(void *arg);
static void example_apply_remote_mode(bool auto_mode);
static void example_apply_remote_control(const char *device, int state);
static void example_handle_voice_broadcast(const cJSON *root);
static void example_handle_voice_command_frame(const uint8_t *frame, size_t frame_len);

typedef struct {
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
    bool has_location;
    bool has_weather;
    char location[48];
    char weather[24];
} example_env_state_t;

static example_env_state_t s_env_state = {0};
static bool s_pump_on = false;
static bool s_fan_on = false;
static uint8_t s_window_state = 0xFF;
static bool s_pest_lamp_on = false;
static uint8_t s_buzzer_mode = 0;
static bool s_qt_link_ready = false;
static char s_crop_advice_text[192] = {0};
static char s_control_advice_text[192] = {0};
static char s_ai_risk_text[16] = {0};

#if CONFIG_EXAMPLE_LCD_TOUCH_ENABLED
esp_lcd_touch_handle_t tp = NULL;
static bool s_touch_available = false;
static bool s_last_touch_pressed = false;
#endif

static bool example_notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
    lv_disp_drv_t *disp_driver = (lv_disp_drv_t *)user_ctx;
    lv_disp_flush_ready(disp_driver);
    return false;
}

static void example_lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map)
{
    esp_lcd_panel_handle_t panel_handle = (esp_lcd_panel_handle_t) drv->user_data;
    int offsetx1 = area->x1;
    int offsetx2 = area->x2;
    int offsety1 = area->y1;
    int offsety2 = area->y2;
    // copy a buffer's content to a specific area of the display
    esp_lcd_panel_draw_bitmap(panel_handle, offsetx1, offsety1, offsetx2 + 1, offsety2 + 1, color_map);
}

/* Rotate display and touch, when rotated screen in LVGL. Called when driver parameters are updated. */
static void example_lvgl_port_update_callback(lv_disp_drv_t *drv)
{
    esp_lcd_panel_handle_t panel_handle = (esp_lcd_panel_handle_t) drv->user_data;

    switch (drv->rotated) {
    case LV_DISP_ROT_NONE:
        // Rotate LCD display
        esp_lcd_panel_swap_xy(panel_handle, false);
        esp_lcd_panel_mirror(panel_handle, true, false);
#if CONFIG_EXAMPLE_LCD_TOUCH_ENABLED
        /* 鍙湁瑙︽懜鍒濆鍖栨垚鍔熷悗锛屾墠鍘绘洿鏂拌Е鎽稿潗鏍囨柟鍚?*/
        if (tp != NULL) {
            /* 鏍规嵁瀹炴祴鍧愭爣缁撴灉锛屽綋鍓嶅睆骞曟柟鍚戜笅闇€瑕佸悓鏃堕暅鍍?X/Y */
            esp_lcd_touch_set_mirror_y(tp, true);
            esp_lcd_touch_set_mirror_x(tp, true);
        }
#endif
        break;
    case LV_DISP_ROT_90:
        // Rotate LCD display
        esp_lcd_panel_swap_xy(panel_handle, true);
        esp_lcd_panel_mirror(panel_handle, true, true);
#if CONFIG_EXAMPLE_LCD_TOUCH_ENABLED
        if (tp != NULL) {
            esp_lcd_touch_set_mirror_y(tp, false);
            esp_lcd_touch_set_mirror_x(tp, false);
        }
#endif
        break;
    case LV_DISP_ROT_180:
        // Rotate LCD display
        esp_lcd_panel_swap_xy(panel_handle, false);
        esp_lcd_panel_mirror(panel_handle, false, true);
#if CONFIG_EXAMPLE_LCD_TOUCH_ENABLED
        if (tp != NULL) {
            esp_lcd_touch_set_mirror_y(tp, false);
            esp_lcd_touch_set_mirror_x(tp, false);
        }
#endif
        break;
    case LV_DISP_ROT_270:
        // Rotate LCD display
        esp_lcd_panel_swap_xy(panel_handle, true);
        esp_lcd_panel_mirror(panel_handle, false, false);
#if CONFIG_EXAMPLE_LCD_TOUCH_ENABLED
        if (tp != NULL) {
            esp_lcd_touch_set_mirror_y(tp, false);
            esp_lcd_touch_set_mirror_x(tp, false);
        }
#endif
        break;
    }
}

/* 鎶婅Е鎽歌姱鐗囪繑鍥炵殑鍘熷鍧愭爣鏄犲皠鍒板睆骞曞垎杈ㄧ巼鑼冨洿鍐?*/
static uint16_t example_map_touch_value(uint16_t value, uint16_t in_min, uint16_t in_max, uint16_t out_max)
{
    if (value <= in_min) {
        return 0;
    }
    if (value >= in_max) {
        return out_max;
    }

    return (uint16_t)(((uint32_t)(value - in_min) * out_max) / (in_max - in_min));
}

#if CONFIG_EXAMPLE_LCD_TOUCH_ENABLED
static void example_lvgl_touch_cb(lv_indev_drv_t * drv, lv_indev_data_t * data)
{
    esp_lcd_touch_point_data_t touch_point[1] = {0};
    uint8_t touchpad_cnt = 0;

    /* Read touch controller data */
    esp_lcd_touch_read_data(drv->user_data);

    /* 浣跨敤鏂扮増鎺ュ彛璇诲彇瑙︽懜鐐癸紝閬垮厤 deprecated 璀﹀憡 */
    esp_err_t touch_ret = esp_lcd_touch_get_data(drv->user_data, touch_point, &touchpad_cnt, 1);
    bool touchpad_pressed = (touch_ret == ESP_OK) && (touchpad_cnt > 0);

    if (touchpad_pressed) {
        uint16_t mapped_x = example_map_touch_value(touch_point[0].x,
                                                    EXAMPLE_TOUCH_X_MIN,
                                                    EXAMPLE_TOUCH_X_MAX,
                                                    EXAMPLE_LCD_H_RES - 1);
        uint16_t mapped_y = example_map_touch_value(touch_point[0].y,
                                                    EXAMPLE_TOUCH_Y_MIN,
                                                    EXAMPLE_TOUCH_Y_MAX,
                                                    EXAMPLE_LCD_V_RES - 1);
        uint16_t user_x = mapped_x;
        uint16_t user_y = (EXAMPLE_LCD_V_RES - 1) - mapped_y;

        data->point.x = mapped_x;
        data->point.y = mapped_y;
        data->state = LV_INDEV_STATE_PRESSED;

        /* 鍚屾椂鎵撳嵃涓ゅ鍧愭爣锛?         * 1. lvgl_x/lvgl_y锛歀VGL 榛樿鍧愭爣锛屽乏涓婅涓哄師鐐?         * 2. user_x/user_y锛氬涔犳洿鐩磋鐨勫潗鏍囷紝宸︿笅瑙掍负鍘熺偣
         */
        ESP_LOGI(TAG,
                 "Touch pressed, raw_x=%d, raw_y=%d, lvgl_x=%d, lvgl_y=%d, user_x=%d, user_y=%d",
                 touch_point[0].x, touch_point[0].y, mapped_x, mapped_y, user_x, user_y);
        s_last_touch_pressed = true;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;

        /* 鍙湁鍦ㄥ垰鍒氭澗鎵嬬殑鐬棿鎵撳嵃涓€娆★紝閬垮厤涓插彛琚ぇ閲忛噸澶嶆棩蹇楀埛灞?*/
        if (s_last_touch_pressed) {
            ESP_LOGI(TAG, "Touch released");
            s_last_touch_pressed = false;
        }
    }
}
#endif

static void example_increase_lvgl_tick(void *arg)
{
    /* Tell LVGL how many milliseconds has elapsed */
    lv_tick_inc(EXAMPLE_LVGL_TICK_PERIOD_MS);
}

bool example_lvgl_lock(int timeout_ms)
{
    // Convert timeout in milliseconds to FreeRTOS ticks
    // If `timeout_ms` is set to -1, the program will block until the condition is met
    const TickType_t timeout_ticks = (timeout_ms == -1) ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTakeRecursive(lvgl_mux, timeout_ticks) == pdTRUE;
}

void example_lvgl_unlock(void)
{
    xSemaphoreGiveRecursive(lvgl_mux);
}

static bool example_state_lock(int timeout_ms)
{
    const TickType_t timeout_ticks = (timeout_ms == -1) ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTake(state_mux, timeout_ticks) == pdTRUE;
}

static void example_state_unlock(void)
{
    xSemaphoreGive(state_mux);
}

static void example_state_snapshot(example_env_state_t *snapshot)
{
    if (snapshot == NULL) {
        return;
    }

    memset(snapshot, 0, sizeof(*snapshot));
    if (example_state_lock(100)) {
        *snapshot = s_env_state;
        example_state_unlock();
    }
}

static void example_state_store_advice_text(const char *crop_text,
                                            const char *control_text,
                                            const char *risk_text)
{
    if (!example_state_lock(100)) {
        return;
    }

    if (crop_text != NULL && crop_text[0] != '\0') {
        strlcpy(s_crop_advice_text, crop_text, sizeof(s_crop_advice_text));
    }
    if (control_text != NULL && control_text[0] != '\0') {
        strlcpy(s_control_advice_text, control_text, sizeof(s_control_advice_text));
    }
    if (risk_text != NULL && risk_text[0] != '\0') {
        strlcpy(s_ai_risk_text, risk_text, sizeof(s_ai_risk_text));
    }

    example_state_unlock();
}

static void example_state_snapshot_runtime(bool *pump_on,
                                           bool *fan_on,
                                           uint8_t *window_state,
                                           bool *pest_lamp_on,
                                           uint8_t *buzzer_mode,
                                           char *crop_text,
                                           size_t crop_text_size,
                                           char *control_text,
                                           size_t control_text_size,
                                           char *risk_text,
                                           size_t risk_text_size)
{
    if (!example_state_lock(100)) {
        return;
    }

    if (pump_on != NULL) {
        *pump_on = s_pump_on;
    }
    if (fan_on != NULL) {
        *fan_on = s_fan_on;
    }
    if (window_state != NULL) {
        *window_state = s_window_state <= 2 ? s_window_state : 0;
    }
    if (pest_lamp_on != NULL) {
        *pest_lamp_on = s_pest_lamp_on;
    }
    if (buzzer_mode != NULL) {
        *buzzer_mode = s_buzzer_mode <= 2 ? s_buzzer_mode : 0;
    }
    if (crop_text != NULL && crop_text_size > 0) {
        strlcpy(crop_text, s_crop_advice_text, crop_text_size);
    }
    if (control_text != NULL && control_text_size > 0) {
        strlcpy(control_text, s_control_advice_text, control_text_size);
    }
    if (risk_text != NULL && risk_text_size > 0) {
        strlcpy(risk_text, s_ai_risk_text, risk_text_size);
    }

    example_state_unlock();
}

static void example_lvgl_port_task(void *arg)
{
    ESP_LOGI(TAG, "Starting LVGL task");
    uint32_t task_delay_ms = EXAMPLE_LVGL_TASK_MAX_DELAY_MS;
    while (1) {
        // Lock the mutex due to the LVGL APIs are not thread-safe
        if (example_lvgl_lock(-1)) {
            task_delay_ms = lv_timer_handler();
            // Release the mutex
            example_lvgl_unlock();
        }
        if (task_delay_ms > EXAMPLE_LVGL_TASK_MAX_DELAY_MS) {
            task_delay_ms = EXAMPLE_LVGL_TASK_MAX_DELAY_MS;
        } else if (task_delay_ms < EXAMPLE_LVGL_TASK_MIN_DELAY_MS) {
            task_delay_ms = EXAMPLE_LVGL_TASK_MIN_DELAY_MS;
        }
        vTaskDelay(pdMS_TO_TICKS(task_delay_ms));
    }
}

static void example_dht11_task(void *arg)
{
    ESP_LOGI(TAG, "Starting DHT11 task on GPIO%d", EXAMPLE_PIN_NUM_DHT11);
    ESP_LOGI(TAG, "Waiting %d ms for DHT11 power-up stabilization", EXAMPLE_DHT11_STARTUP_DELAY_MS);
    vTaskDelay(pdMS_TO_TICKS(EXAMPLE_DHT11_STARTUP_DELAY_MS));

    while (1) {
        int temperature_c = 0;
        int humidity_percent = 0;
        esp_err_t ret = ESP_FAIL;

        for (int attempt = 1; attempt <= EXAMPLE_DHT11_RETRY_COUNT; attempt++) {
            ret = dht11_read(EXAMPLE_PIN_NUM_DHT11, &temperature_c, &humidity_percent);
            if (ret == ESP_OK) {
                break;
            }
            ESP_LOGW(TAG, "DHT11 attempt %d/%d failed: %s",
                     attempt, EXAMPLE_DHT11_RETRY_COUNT, esp_err_to_name(ret));
            if (attempt < EXAMPLE_DHT11_RETRY_COUNT) {
                vTaskDelay(pdMS_TO_TICKS(1000));
            }
        }

        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "DHT11(GPIO%d): temperature=%dC humidity=%d%%",
                     EXAMPLE_PIN_NUM_DHT11, temperature_c, humidity_percent);
            s_dht11_consecutive_failures = 0;

            if (example_state_lock(100)) {
                s_env_state.temperature_c = temperature_c;
                s_env_state.humidity_percent = humidity_percent;
                s_env_state.has_temperature = true;
                s_env_state.has_humidity = true;
                example_state_unlock();
            }

            if (example_lvgl_lock(100)) {
                example_lvgl_set_dht11(temperature_c, humidity_percent, true);
                example_lvgl_unlock();
            }
        } else {
            ESP_LOGW(TAG, "DHT11(GPIO%d) read failed: %s",
                     EXAMPLE_PIN_NUM_DHT11, esp_err_to_name(ret));
            s_dht11_consecutive_failures++;

            if (s_dht11_consecutive_failures >= EXAMPLE_DHT11_STALE_FAILURE_LIMIT) {
                if (example_state_lock(100)) {
                    s_env_state.has_temperature = false;
                    s_env_state.has_humidity = false;
                    example_state_unlock();
                }

                if (example_lvgl_lock(100)) {
                    example_lvgl_set_dht11(0, 0, false);
                    example_lvgl_unlock();
                }
            } else {
                ESP_LOGW(TAG,
                         "DHT11 keeping last valid reading, consecutive failures=%lu/%d",
                         (unsigned long)s_dht11_consecutive_failures,
                         EXAMPLE_DHT11_STALE_FAILURE_LIMIT);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(EXAMPLE_DHT11_PERIOD_MS));
    }
}

static void example_light_sensor_task(void *arg)
{
    ESP_LOGI(TAG, "Starting light sensor task on GPIO%d", EXAMPLE_PIN_NUM_LIGHT_ADC);

    while (1) {
        light_sensor_reading_t reading = {0};
        esp_err_t ret = light_sensor_read(&reading);

        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "LIGHT(GPIO%d): raw=%d voltage=%dmV intensity=%d%%",
                     EXAMPLE_PIN_NUM_LIGHT_ADC,
                     reading.raw,
                     reading.voltage_mv,
                     reading.intensity_percent);

            if (example_state_lock(100)) {
                s_env_state.light_percent = reading.intensity_percent;
                s_env_state.has_light = true;
                example_state_unlock();
            }

            if (example_lvgl_lock(100)) {
                example_lvgl_set_light(reading.intensity_percent, true);
                example_lvgl_unlock();
            }
        } else {
            ESP_LOGW(TAG, "LIGHT(GPIO%d) read failed: %s",
                     EXAMPLE_PIN_NUM_LIGHT_ADC, esp_err_to_name(ret));

            if (example_state_lock(100)) {
                s_env_state.has_light = false;
                example_state_unlock();
            }

            if (example_lvgl_lock(100)) {
                example_lvgl_set_light(0, false);
                example_lvgl_unlock();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(EXAMPLE_LIGHT_PERIOD_MS));
    }
}

static void example_soil_moisture_task(void *arg)
{
    ESP_LOGI(TAG, "Starting soil moisture task on GPIO%d", EXAMPLE_PIN_NUM_SOIL_ADC);

    while (1) {
        soil_moisture_reading_t reading = {0};
        esp_err_t ret = soil_moisture_read(&reading);

        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "SOIL(GPIO%d): raw=%d voltage=%dmV moisture=%d%%",
                     EXAMPLE_PIN_NUM_SOIL_ADC,
                     reading.raw,
                     reading.voltage_mv,
                     reading.moisture_percent);

            if (example_state_lock(100)) {
                s_env_state.soil_moisture_percent = reading.moisture_percent;
                s_env_state.has_soil_moisture = true;
                example_state_unlock();
            }

            if (example_lvgl_lock(100)) {
                example_lvgl_set_soil_moisture(reading.moisture_percent, true);
                example_lvgl_unlock();
            }
        } else {
            ESP_LOGW(TAG, "SOIL(GPIO%d) read failed: %s",
                     EXAMPLE_PIN_NUM_SOIL_ADC, esp_err_to_name(ret));

            if (example_state_lock(100)) {
                s_env_state.has_soil_moisture = false;
                example_state_unlock();
            }

            if (example_lvgl_lock(100)) {
                example_lvgl_set_soil_moisture(0, false);
                example_lvgl_unlock();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(EXAMPLE_SOIL_PERIOD_MS));
    }
}

static void example_co2_task(void *arg)
{
    ESP_LOGI(TAG, "Starting CO2 task on UART%d RX=GPIO%d",
             EXAMPLE_CO2_UART_NUM, EXAMPLE_PIN_NUM_CO2_RX);

    while (1) {
        uint16_t co2_ppm = 0;
        esp_err_t ret = co2_sensor_read(&co2_ppm, EXAMPLE_CO2_READ_TIMEOUT_MS);

        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "CO2(UART%d): %u ppm",
                     EXAMPLE_CO2_UART_NUM, (unsigned int)co2_ppm);

            if (example_state_lock(100)) {
                s_env_state.co2_ppm = (int)co2_ppm;
                s_env_state.has_co2 = true;
                example_state_unlock();
            }

            if (example_lvgl_lock(100)) {
                example_lvgl_set_co2(co2_ppm, true);
                example_lvgl_unlock();
            }
        } else {
            ESP_LOGW(TAG, "CO2(UART%d) read failed: %s",
                     EXAMPLE_CO2_UART_NUM, esp_err_to_name(ret));

            if (example_state_lock(100)) {
                s_env_state.has_co2 = false;
                example_state_unlock();
            }

            if (example_lvgl_lock(100)) {
                example_lvgl_set_co2(0, false);
                example_lvgl_unlock();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(EXAMPLE_CO2_PERIOD_MS));
    }
}

static void example_ai_analysis_task(void *arg)
{
    while (1) {
        example_env_state_t snapshot = {0};
        crop_ai_input_t input = {0};
        crop_ai_result_t result = {0};
        char crop_text[192] = {0};
        char control_text[192] = {0};
        esp_err_t ret = ESP_OK;

        if (CONFIG_EXAMPLE_ARK_API_KEY[0] == '\0' || CONFIG_EXAMPLE_ARK_ENDPOINT_ID[0] == '\0') {
            if (example_lvgl_lock(100)) {
                example_lvgl_set_crop_advice("ARK not configured");
                example_lvgl_set_control_advice("Set ARK key and endpoint first");
                example_lvgl_unlock();
            }
            example_state_store_advice_text("ARK not configured",
                                            "Set ARK key and endpoint first",
                                            "medium");
            vTaskDelay(pdMS_TO_TICKS(10000));
            continue;
        }

        example_state_snapshot(&snapshot);
        if (!snapshot.has_temperature || !snapshot.has_humidity ||
            !snapshot.has_light || !snapshot.has_soil_moisture || !snapshot.has_co2) {
            ESP_LOGW(TAG,
                     "Crop AI waiting for sensor data: temp=%d humidity=%d light=%d soil=%d co2=%d",
                     snapshot.has_temperature,
                     snapshot.has_humidity,
                     snapshot.has_light,
                     snapshot.has_soil_moisture,
                     snapshot.has_co2);
            if (example_lvgl_lock(100)) {
                example_lvgl_set_crop_advice("Waiting for stable sensor data");
                example_lvgl_set_control_advice("Keep WiFi on and collect all data");
                example_lvgl_unlock();
            }
            example_state_store_advice_text("Waiting for stable sensor data",
                                            "Keep WiFi on and collect all data",
                                            "medium");
            vTaskDelay(pdMS_TO_TICKS(15000));
            continue;
        }

        input.crop_name = CONFIG_EXAMPLE_CROP_NAME;
        input.location = snapshot.has_location ? snapshot.location : "unknown area";
        input.weather = snapshot.has_weather ? snapshot.weather : "unknown weather";
        input.temperature_c = snapshot.temperature_c;
        input.humidity_percent = snapshot.humidity_percent;
        input.co2_ppm = snapshot.co2_ppm;
        input.light_percent = snapshot.light_percent;
        input.soil_moisture_percent = snapshot.soil_moisture_percent;
        input.has_temperature = snapshot.has_temperature;
        input.has_humidity = snapshot.has_humidity;
        input.has_co2 = snapshot.has_co2;
        input.has_light = snapshot.has_light;
        input.has_soil_moisture = snapshot.has_soil_moisture;

        ret = crop_ai_service_analyze(&input, &result);
        if (ret == ESP_OK && result.valid) {
            bool auto_mode = false;

            strlcpy(crop_text, result.summary, sizeof(crop_text));
            strlcat(crop_text, " | ", sizeof(crop_text));
            strlcat(crop_text, result.status, sizeof(crop_text));
            strlcpy(control_text, result.control_advice, sizeof(control_text));

            if (example_lvgl_lock(100)) {
                auto_mode = example_lvgl_is_auto_mode();
                if (auto_mode) {
                    example_lvgl_set_control_state(EXAMPLE_CONTROL_PUMP,
                                                   result.suggest_pump_on ? 1 : 0);
                    example_lvgl_set_control_state(EXAMPLE_CONTROL_FAN,
                                                   result.suggest_fan_on ? 1 : 0);
                    example_lvgl_set_control_state(EXAMPLE_CONTROL_PEST_LAMP,
                                                   result.suggest_pest_lamp_on ? 1 : 0);
                }
                example_lvgl_set_crop_advice(crop_text);
                example_lvgl_set_control_advice(control_text);
                example_lvgl_unlock();
            }
            example_state_store_advice_text(crop_text, control_text, result.risk);
            if (auto_mode) {
                example_set_pump(result.suggest_pump_on);
                example_set_fan(result.suggest_fan_on);
                example_set_pest_lamp(result.suggest_pest_lamp_on);
            }
            ESP_LOGI(TAG, "crop_ai stack high watermark: %u bytes",
                     (unsigned int)(uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t)));
        } else {
            ESP_LOGW(TAG, "Crop AI analyze failed: %s", esp_err_to_name(ret));
            if (example_lvgl_lock(100)) {
                example_lvgl_set_crop_advice("AI analysis failed, retry later");
                example_lvgl_set_control_advice("Use local soil and pest lamp rules now");
                example_lvgl_unlock();
            }
            example_state_store_advice_text("AI analysis failed, retry later",
                                            "Use local soil and pest lamp rules now",
                                            "medium");
            ESP_LOGI(TAG, "crop_ai stack high watermark: %u bytes",
                     (unsigned int)(uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t)));
        }

        vTaskDelay(pdMS_TO_TICKS(CONFIG_EXAMPLE_AI_ANALYSIS_PERIOD_MS));
    }
}

static void example_set_pest_lamp(bool on)
{
    if (s_pest_lamp_on == on) {
        return;
    }

    gpio_set_level(EXAMPLE_PIN_NUM_PEST_LAMP, on ? 1 : 0);
    if (state_mux != NULL && example_state_lock(100)) {
        s_pest_lamp_on = on;
        example_state_unlock();
    } else {
        s_pest_lamp_on = on;
    }
    ESP_LOGI(TAG,
             "Pest lamp(GPIO%d): %s",
             EXAMPLE_PIN_NUM_PEST_LAMP,
             on ? "ON (high level)" : "OFF (low level)");
}

static void example_set_pump(bool on)
{
    if (s_pump_on == on) {
        return;
    }

    gpio_set_level(EXAMPLE_PIN_NUM_PUMP, on ? 1 : 0);
    if (state_mux != NULL && example_state_lock(100)) {
        s_pump_on = on;
        example_state_unlock();
    } else {
        s_pump_on = on;
    }
    ESP_LOGI(TAG,
             "Pump(GPIO%d): %s",
             EXAMPLE_PIN_NUM_PUMP,
             on ? "ON (high level)" : "OFF (low level)");
}

static void example_set_fan(bool on)
{
    if (s_fan_on == on) {
        return;
    }

    gpio_set_level(EXAMPLE_PIN_NUM_FAN, on ? 1 : 0);
    if (state_mux != NULL && example_state_lock(100)) {
        s_fan_on = on;
        example_state_unlock();
    } else {
        s_fan_on = on;
    }
    ESP_LOGI(TAG,
             "Fan(GPIO%d): %s",
             EXAMPLE_PIN_NUM_FAN,
             on ? "ON (high level)" : "OFF (low level)");
}

static void example_set_buzzer_mode(uint8_t mode)
{
    uint32_t freq_hz = 0;

    if (mode > 2) {
        mode = 0;
    }
    if (s_buzzer_mode == mode) {
        return;
    }

    if (state_mux != NULL && example_state_lock(100)) {
        s_buzzer_mode = mode;
        example_state_unlock();
    } else {
        s_buzzer_mode = mode;
    }
    if (mode == 1) {
        freq_hz = EXAMPLE_BUZZER_LOCUST_FREQ_HZ;
    } else if (mode == 2) {
        freq_hz = EXAMPLE_BUZZER_CABBAGE_WORM_FREQ_HZ;
    }

    if (freq_hz == 0) {
        ledc_stop(EXAMPLE_BUZZER_LEDC_MODE, EXAMPLE_BUZZER_LEDC_CHANNEL, 0);
        ESP_LOGI(TAG, "Buzzer(GPIO%d): OFF", EXAMPLE_PIN_NUM_BUZZER);
        return;
    }

    ledc_set_freq(EXAMPLE_BUZZER_LEDC_MODE, EXAMPLE_BUZZER_LEDC_TIMER, freq_hz);
    ledc_set_duty(EXAMPLE_BUZZER_LEDC_MODE, EXAMPLE_BUZZER_LEDC_CHANNEL, EXAMPLE_BUZZER_DUTY);
    ledc_update_duty(EXAMPLE_BUZZER_LEDC_MODE, EXAMPLE_BUZZER_LEDC_CHANNEL);
    ESP_LOGI(TAG,
             "Buzzer(GPIO%d): mode=%u freq=%luHz duty=%d",
             EXAMPLE_PIN_NUM_BUZZER,
             (unsigned int)mode,
             (unsigned long)freq_hz,
             EXAMPLE_BUZZER_DUTY);
}

static uint32_t example_window_servo_us_to_duty(uint32_t pulse_width_us)
{
    const uint32_t period_us = 1000000UL / EXAMPLE_WINDOW_SERVO_FREQ_HZ;
    const uint32_t max_duty = (1UL << EXAMPLE_WINDOW_LEDC_DUTY_RES) - 1UL;
    return (pulse_width_us * max_duty) / period_us;
}

static void example_set_window_state(uint8_t state)
{
    uint32_t pulse_width_us = EXAMPLE_WINDOW_SERVO_CLOSED_US;
    uint32_t duty = 0;
    const char *state_name = "CLOSED";

    if (state > 2) {
        state = 0;
    }
    if (s_window_state == state) {
        return;
    }

    if (state == 1) {
        pulse_width_us = EXAMPLE_WINDOW_SERVO_HALF_US;
        state_name = "HALF OPEN";
    } else if (state == 2) {
        pulse_width_us = EXAMPLE_WINDOW_SERVO_FULL_US;
        state_name = "FULL OPEN";
    }

    duty = example_window_servo_us_to_duty(pulse_width_us);
    ledc_set_duty(EXAMPLE_WINDOW_LEDC_MODE, EXAMPLE_WINDOW_LEDC_CHANNEL, duty);
    ledc_update_duty(EXAMPLE_WINDOW_LEDC_MODE, EXAMPLE_WINDOW_LEDC_CHANNEL);
    if (state_mux != NULL && example_state_lock(100)) {
        s_window_state = state;
        example_state_unlock();
    } else {
        s_window_state = state;
    }

    ESP_LOGI(TAG,
             "Window servo(GPIO%d): %s angle=%u pulse=%luus duty=%lu",
             EXAMPLE_PIN_NUM_WINDOW_SERVO,
             state_name,
             (unsigned int)(state * 90U),
             (unsigned long)pulse_width_us,
             (unsigned long)duty);
}

static void example_control_changed(example_control_id_t control_id, uint8_t state)
{
    switch (control_id) {
    case EXAMPLE_CONTROL_PUMP:
        example_set_pump(state != 0);
        break;
    case EXAMPLE_CONTROL_FAN:
        example_set_fan(state != 0);
        break;
    case EXAMPLE_CONTROL_PEST_LAMP:
        example_set_pest_lamp(state != 0);
        break;
    case EXAMPLE_CONTROL_BUZZER:
        example_set_buzzer_mode(state);
        break;
    case EXAMPLE_CONTROL_WINDOW:
        example_set_window_state(state);
        break;
    default:
        ESP_LOGI(TAG, "Control %d changed to state=%u", (int)control_id, (unsigned int)state);
        break;
    }
}

static void example_usb_send_json_object(cJSON *root)
{
    char *json_text = NULL;

    if (root == NULL || !s_qt_link_ready) {
        return;
    }

    json_text = cJSON_PrintUnformatted(root);
    if (json_text == NULL) {
        return;
    }

    uart_write_bytes(EXAMPLE_QT_LINK_UART_NUM, json_text, strlen(json_text));
    uart_write_bytes(EXAMPLE_QT_LINK_UART_NUM, "\n", 1);
    cJSON_free(json_text);
}

static void example_send_voice_rx_json(const uint8_t *data, size_t length)
{
    cJSON *root = NULL;
    char hex_text[3 * 64 + 1] = {0};
    char ascii_text[64 + 1] = {0};
    size_t max_len = length > 64 ? 64 : length;
    size_t hex_pos = 0;

    if (data == NULL || length == 0 || !s_qt_link_ready) {
        return;
    }

    for (size_t i = 0; i < max_len; i++) {
        uint8_t ch = data[i];
        ascii_text[i] = (ch >= 32 && ch <= 126) ? (char)ch : '.';

        int written = snprintf(&hex_text[hex_pos],
                               sizeof(hex_text) - hex_pos,
                               (i + 1 < max_len) ? "%02X " : "%02X",
                               (unsigned int)ch);
        if (written <= 0) {
            break;
        }
        hex_pos += (size_t)written;
        if (hex_pos >= sizeof(hex_text)) {
            break;
        }
    }

    root = cJSON_CreateObject();
    if (root == NULL) {
        return;
    }

    cJSON_AddStringToObject(root, "type", "voice_rx");
    cJSON_AddNumberToObject(root, "len", (double)length);
    cJSON_AddStringToObject(root, "hex", hex_text);
    cJSON_AddStringToObject(root, "text", ascii_text);
    example_usb_send_json_object(root);
    cJSON_Delete(root);
}

static bool example_text_contains_any(const char *text, const char *const *keywords, size_t keyword_count)
{
    if (text == NULL || text[0] == '\0' || keywords == NULL) {
        return false;
    }

    for (size_t i = 0; i < keyword_count; i++) {
        if (keywords[i] != NULL && keywords[i][0] != '\0' && strstr(text, keywords[i]) != NULL) {
            return true;
        }
    }

    return false;
}

static esp_err_t example_voice_send_id(uint8_t voice_id)
{
    return voice_module_broadcast_id(voice_id);
}

static void example_voice_send_two_ids(uint8_t first_id, uint8_t second_id)
{
    if (example_voice_send_id(first_id) == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(EXAMPLE_VOICE_REPLY_GAP_MS));
    }
    (void)example_voice_send_id(second_id);
}

static uint8_t example_voice_map_temperature_id(const example_env_state_t *snapshot)
{
    if (snapshot == NULL || !snapshot->has_temperature) {
        return EXAMPLE_VOICE_ID_DATA_UPDATING;
    }

    if (snapshot->temperature_c < 20 || snapshot->temperature_c > 35) {
        return EXAMPLE_VOICE_ID_DATA_UPDATING;
    }

    return (uint8_t)(EXAMPLE_VOICE_ID_TEMP_20 + (snapshot->temperature_c - 20));
}

static uint8_t example_voice_map_weather_id(const example_env_state_t *snapshot)
{
    if (snapshot == NULL || !snapshot->has_weather || snapshot->weather[0] == '\0') {
        return EXAMPLE_VOICE_ID_WEATHER_UNKNOWN;
    }

    if (strstr(snapshot->weather, "\xE9\x9B\xA8") != NULL) {
        return EXAMPLE_VOICE_ID_WEATHER_RAINY;
    }
    if (strstr(snapshot->weather, "\xE4\xBA\x91") != NULL) {
        return EXAMPLE_VOICE_ID_WEATHER_CLOUDY;
    }
    if (strstr(snapshot->weather, "\xE9\x98\xB4") != NULL) {
        return EXAMPLE_VOICE_ID_WEATHER_OVERCAST;
    }
    if (strstr(snapshot->weather, "\xE6\x99\xB4") != NULL) {
        return EXAMPLE_VOICE_ID_WEATHER_SUNNY;
    }

    return EXAMPLE_VOICE_ID_WEATHER_UNKNOWN;
}

static uint8_t example_voice_map_growth_id(const char *crop_text)
{
    static const char *const good_keywords[] = {"\xE8\x89\xAF\xE5\xA5\xBD", "\xE7\xA8\xB3\xE5\xAE\x9A", "\xE9\x80\x82\xE5\xAE\x9C"};
    static const char *const normal_keywords[] = {"\xE6\xAD\xA3\xE5\xB8\xB8", "\xE5\x9F\xBA\xE6\x9C\xAC\xE6\xAD\xA3\xE5\xB8\xB8"};
    static const char *const weak_keywords[] = {"\xE5\x81\x8F\xE5\xBC\xB1", "\xE5\xBC\x82\xE5\xB8\xB8", "\xE9\xA3\x8E\xE9\x99\xA9", "\xE4\xB8\x8D\xE5\x88\xA9"};

    if (crop_text == NULL || crop_text[0] == '\0') {
        return EXAMPLE_VOICE_ID_DATA_UPDATING;
    }
    if (example_text_contains_any(crop_text, good_keywords, sizeof(good_keywords) / sizeof(good_keywords[0]))) {
        return EXAMPLE_VOICE_ID_GROWTH_GOOD;
    }
    if (example_text_contains_any(crop_text, normal_keywords, sizeof(normal_keywords) / sizeof(normal_keywords[0]))) {
        return EXAMPLE_VOICE_ID_GROWTH_NORMAL;
    }
    if (example_text_contains_any(crop_text, weak_keywords, sizeof(weak_keywords) / sizeof(weak_keywords[0]))) {
        return EXAMPLE_VOICE_ID_GROWTH_WEAK;
    }

    return EXAMPLE_VOICE_ID_GROWTH_STABLE;
}

static uint8_t example_voice_map_advice_id(const example_env_state_t *snapshot,
                                           const char *crop_text,
                                           const char *control_text)
{
    static const char *const water_keywords[] = {"\xE8\xA1\xA5\xE6\xB0\xB4", "\xE7\x81\x8C\xE6\xBA\x89"};
    static const char *const fan_keywords[] = {"\xE9\x80\x9A\xE9\xA3\x8E", "\xE9\xA3\x8E\xE6\x89\x87", "\xE5\xA4\xA9\xE7\xAA\x97"};
    static const char *const pest_keywords[] = {"\xE8\x99\xAB\xE5\xAE\xB3", "\xE8\xAF\xB1\xE8\x99\xAB"};

    if (control_text != NULL && example_text_contains_any(control_text, water_keywords, sizeof(water_keywords) / sizeof(water_keywords[0]))) {
        return EXAMPLE_VOICE_ID_ADVICE_WATER;
    }
    if (control_text != NULL && example_text_contains_any(control_text, pest_keywords, sizeof(pest_keywords) / sizeof(pest_keywords[0]))) {
        return EXAMPLE_VOICE_ID_ADVICE_PEST;
    }
    if (control_text != NULL && example_text_contains_any(control_text, fan_keywords, sizeof(fan_keywords) / sizeof(fan_keywords[0]))) {
        return EXAMPLE_VOICE_ID_ADVICE_FAN;
    }
    if (crop_text != NULL && example_text_contains_any(crop_text, water_keywords, sizeof(water_keywords) / sizeof(water_keywords[0]))) {
        return EXAMPLE_VOICE_ID_ADVICE_WATER;
    }
    if (crop_text != NULL && example_text_contains_any(crop_text, pest_keywords, sizeof(pest_keywords) / sizeof(pest_keywords[0]))) {
        return EXAMPLE_VOICE_ID_ADVICE_PEST;
    }
    if (snapshot != NULL && snapshot->has_temperature && snapshot->temperature_c > 32) {
        return EXAMPLE_VOICE_ID_ADVICE_COOL;
    }
    if (snapshot != NULL && snapshot->has_co2 && snapshot->co2_ppm > 1200) {
        return EXAMPLE_VOICE_ID_ADVICE_LINKAGE;
    }
    if (snapshot != NULL && snapshot->has_soil_moisture && snapshot->soil_moisture_percent < 35) {
        return EXAMPLE_VOICE_ID_ADVICE_SOIL;
    }

    return EXAMPLE_VOICE_ID_ADVICE_OBSERVE;
}

static uint8_t example_voice_map_env_id(const example_env_state_t *snapshot)
{
    if (snapshot == NULL || !snapshot->has_temperature || !snapshot->has_light ||
        !snapshot->has_soil_moisture || !snapshot->has_co2) {
        return EXAMPLE_VOICE_ID_DATA_UPDATING;
    }

    if (snapshot->soil_moisture_percent < 35) {
        return EXAMPLE_VOICE_ID_ENV_SOIL_LOW;
    }
    if (snapshot->soil_moisture_percent > 80) {
        return EXAMPLE_VOICE_ID_ENV_SOIL_HIGH;
    }
    if (snapshot->light_percent < 30) {
        return EXAMPLE_VOICE_ID_ENV_LIGHT_LOW;
    }
    if (snapshot->co2_ppm > 1200) {
        return EXAMPLE_VOICE_ID_ENV_CO2_HIGH;
    }
    if (snapshot->temperature_c > 32) {
        return EXAMPLE_VOICE_ID_ENV_TEMP_HIGH;
    }

    return EXAMPLE_VOICE_ID_ENV_TOMATO_OK;
}

static bool example_voice_has_pest_risk(const char *crop_text,
                                        const char *control_text,
                                        const char *risk_text,
                                        bool pest_lamp_on)
{
    static const char *const pest_keywords[] = {"\xE8\x99\xAB\xE5\xAE\xB3", "\xE8\xAF\xB1\xE8\x99\xAB", "\xE9\xA3\x8E\xE9\x99\xA9"};

    if (risk_text != NULL && risk_text[0] != '\0' &&
        (strcasecmp(risk_text, "medium") == 0 || strcasecmp(risk_text, "high") == 0)) {
        return true;
    }
    if (pest_lamp_on) {
        return true;
    }
    if (control_text != NULL &&
        example_text_contains_any(control_text, pest_keywords, sizeof(pest_keywords) / sizeof(pest_keywords[0]))) {
        return true;
    }
    if (crop_text != NULL &&
        example_text_contains_any(crop_text, pest_keywords, sizeof(pest_keywords) / sizeof(pest_keywords[0]))) {
        return true;
    }

    return false;
}

static void example_voice_reply_pest_status(const char *crop_text,
                                            const char *control_text,
                                            const char *risk_text,
                                            bool pest_lamp_on)
{
    if (risk_text == NULL || risk_text[0] == '\0') {
        (void)example_voice_send_id(EXAMPLE_VOICE_ID_PEST_PENDING);
        return;
    }

    if (example_voice_has_pest_risk(crop_text, control_text, risk_text, pest_lamp_on)) {
        (void)example_voice_send_id(EXAMPLE_VOICE_ID_ADVICE_PEST);
        return;
    }

    (void)example_voice_send_id(EXAMPLE_VOICE_ID_PEST_NONE);
}

static void example_handle_voice_command_frame(const uint8_t *frame, size_t frame_len)
{
    example_env_state_t snapshot = {0};
    char crop_text[192] = {0};
    char control_text[192] = {0};
    char risk_text[16] = {0};
    bool pest_lamp_on = false;
    uint8_t command_id = 0;
    uint8_t voice_id = EXAMPLE_VOICE_ID_DATA_UPDATING;

    if (frame == NULL || frame_len != 5) {
        return;
    }

    if (frame[0] != 0xAA || frame[1] != 0x55 || frame[2] != 0x03 || frame[4] != 0xFB) {
        return;
    }

    command_id = frame[3];
    example_state_snapshot(&snapshot);
    example_state_snapshot_runtime(NULL, NULL, NULL, &pest_lamp_on, NULL,
                                   crop_text, sizeof(crop_text),
                                   control_text, sizeof(control_text),
                                   risk_text, sizeof(risk_text));

    switch (command_id) {
    case EXAMPLE_VOICE_CMD_TEMP:
        voice_id = example_voice_map_temperature_id(&snapshot);
        (void)example_voice_send_id(voice_id);
        break;
    case EXAMPLE_VOICE_CMD_WEATHER:
        voice_id = example_voice_map_weather_id(&snapshot);
        (void)example_voice_send_id(voice_id);
        break;
    case EXAMPLE_VOICE_CMD_GROWTH:
        voice_id = example_voice_map_growth_id(crop_text);
        example_voice_send_two_ids(voice_id,
                                   example_voice_map_advice_id(&snapshot, crop_text, control_text));
        break;
    case EXAMPLE_VOICE_CMD_ACTION:
        voice_id = example_voice_map_advice_id(&snapshot, crop_text, control_text);
        (void)example_voice_send_id(voice_id);
        break;
    case EXAMPLE_VOICE_CMD_PEST:
        example_voice_reply_pest_status(crop_text, control_text, risk_text, pest_lamp_on);
        break;
    case EXAMPLE_VOICE_CMD_ENV:
        voice_id = example_voice_map_env_id(&snapshot);
        (void)example_voice_send_id(voice_id);
        break;
    default:
        break;
    }
}

static void example_handle_voice_broadcast(const cJSON *root)
{
    const cJSON *id_item = NULL;
    int id_value = -1;
    esp_err_t ret = ESP_ERR_INVALID_ARG;

    if (root == NULL) {
        return;
    }

    id_item = cJSON_GetObjectItem(root, "id");
    if (!cJSON_IsNumber(id_item)) {
        id_item = cJSON_GetObjectItem(root, "voiceId");
    }
    if (!cJSON_IsNumber(id_item)) {
        ESP_LOGW(TAG, "Voice command missing numeric id/voiceId");
        return;
    }

    id_value = id_item->valueint;
    if (id_value < 0 || id_value > 255) {
        ESP_LOGW(TAG, "Voice command id out of range: %d", id_value);
        return;
    }

    ret = voice_module_broadcast_id((uint8_t)id_value);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Voice broadcast failed: %s", esp_err_to_name(ret));
    }
}

static int example_parse_remote_state(const char *device, const cJSON *state_item)
{
    const char *text = NULL;

    if (cJSON_IsNumber(state_item)) {
        return state_item->valueint;
    }
    if (!cJSON_IsString(state_item) || state_item->valuestring == NULL) {
        return 0;
    }

    text = state_item->valuestring;
    if (device != NULL && strcmp(device, "window") == 0) {
        if (strcasecmp(text, "full") == 0 || strcmp(text, "\xE5\x85\xA8\xE5\xBC\x80") == 0) {
            return 2;
        }
        if (strcasecmp(text, "half") == 0 || strcmp(text, "\xE5\x8D\x8A\xE5\xBC\x80") == 0) {
            return 1;
        }
        return 0;
    }
    if (device != NULL && strcmp(device, "buzzer") == 0) {
        if (strcasecmp(text, "locust") == 0 || strcmp(text, "\xE8\x9D\x97\xE8\x99\xAB") == 0) {
            return 1;
        }
        if (strcasecmp(text, "cabbage_worm") == 0 || strcmp(text, "\xE8\x8F\x9C\xE9\x9D\x92\xE8\x99\xAB") == 0) {
            return 2;
        }
        return 0;
    }

    if (strcasecmp(text, "on") == 0 || strcmp(text, "1") == 0 || strcasecmp(text, "true") == 0 ||
        strcmp(text, "\xE5\xBC\x80") == 0) {
        return 1;
    }
    return 0;
}

static void example_apply_remote_mode(bool auto_mode)
{
    if (example_lvgl_lock(100)) {
        example_lvgl_set_auto_mode(auto_mode);
        example_lvgl_unlock();
    }

    ESP_LOGI(TAG, "Remote mode set to %s", auto_mode ? "AUTO" : "MANUAL");
}

static void example_apply_remote_control(const char *device, int state)
{
    bool auto_mode = true;

    if (device == NULL || device[0] == '\0') {
        return;
    }

    if (example_lvgl_lock(100)) {
        auto_mode = example_lvgl_is_auto_mode();
        if (!auto_mode) {
            if (strcmp(device, "pump") == 0) {
                example_lvgl_set_control_state(EXAMPLE_CONTROL_PUMP, state != 0 ? 1 : 0);
            } else if (strcmp(device, "fan") == 0) {
                example_lvgl_set_control_state(EXAMPLE_CONTROL_FAN, state != 0 ? 1 : 0);
            } else if (strcmp(device, "pestLamp") == 0) {
                example_lvgl_set_control_state(EXAMPLE_CONTROL_PEST_LAMP, state != 0 ? 1 : 0);
            } else if (strcmp(device, "buzzer") == 0) {
                example_lvgl_set_control_state(EXAMPLE_CONTROL_BUZZER, (uint8_t)state);
            } else if (strcmp(device, "window") == 0) {
                example_lvgl_set_control_state(EXAMPLE_CONTROL_WINDOW, (uint8_t)state);
            }
        }
        example_lvgl_unlock();
    }

    if (auto_mode) {
        ESP_LOGW(TAG, "Ignore remote control '%s' because UI is still in auto mode", device);
        return;
    }

    if (strcmp(device, "pump") == 0) {
        example_set_pump(state != 0);
    } else if (strcmp(device, "fan") == 0) {
        example_set_fan(state != 0);
    } else if (strcmp(device, "pestLamp") == 0) {
        example_set_pest_lamp(state != 0);
    } else if (strcmp(device, "buzzer") == 0) {
        example_set_buzzer_mode((uint8_t)state);
    } else if (strcmp(device, "window") == 0) {
        example_set_window_state((uint8_t)state);
    } else {
        ESP_LOGW(TAG, "Unknown remote device key: %s", device);
    }
}

static void example_handle_remote_json_line(const char *line)
{
    cJSON *root = NULL;
    cJSON *type = NULL;

    if (line == NULL || line[0] == '\0') {
        return;
    }

    root = cJSON_Parse(line);
    if (root == NULL) {
        ESP_LOGW(TAG, "Remote JSON parse failed: %s", line);
        return;
    }

    type = cJSON_GetObjectItem(root, "type");
    if (cJSON_IsString(type) && strcmp(type->valuestring, "mode") == 0) {
        cJSON *auto_item = cJSON_GetObjectItem(root, "auto");
        if (cJSON_IsBool(auto_item)) {
            example_apply_remote_mode(cJSON_IsTrue(auto_item));
        }
    } else if (cJSON_IsString(type) &&
               (strcmp(type->valuestring, "voice") == 0 ||
                strcmp(type->valuestring, "broadcast") == 0)) {
        example_handle_voice_broadcast(root);
    } else if (cJSON_IsString(type) && strcmp(type->valuestring, "control") == 0) {
        cJSON *device = cJSON_GetObjectItem(root, "device");
        cJSON *state = cJSON_GetObjectItem(root, "state");
        if (cJSON_IsString(device) && state != NULL) {
            example_apply_remote_control(device->valuestring,
                                         example_parse_remote_state(device->valuestring, state));
        }
    } else {
        cJSON *controls = cJSON_GetObjectItem(root, "controls");
        if (cJSON_IsObject(controls)) {
            cJSON *child = NULL;
            cJSON_ArrayForEach(child, controls) {
                if (child->string != NULL) {
                    example_apply_remote_control(child->string,
                                                 example_parse_remote_state(child->string, child));
                }
            }
        }
    }

    cJSON_Delete(root);
}

static void example_qt_link_task(void *arg)
{
    char line[EXAMPLE_QT_RX_LINE_MAX] = {0};
    uint8_t rx_buffer[64] = {0};
    size_t line_len = 0;

    (void)arg;
    ESP_LOGI(TAG, "Starting Qt COM link task on UART%d", EXAMPLE_QT_LINK_UART_NUM);

    while (1) {
        if (!s_qt_link_ready) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        int bytes_read = uart_read_bytes(EXAMPLE_QT_LINK_UART_NUM,
                                         rx_buffer,
                                         sizeof(rx_buffer),
                                         pdMS_TO_TICKS(100));
        if (bytes_read <= 0) {
            continue;
        }

        for (int i = 0; i < bytes_read; i++) {
            char ch = (char)rx_buffer[i];

            if (ch == '\r') {
                continue;
            }

            if (ch == '\n') {
                line[line_len] = '\0';
                if (line_len > 0) {
                    example_handle_remote_json_line(line);
                }
                line_len = 0;
                continue;
            }

            if (line_len < (sizeof(line) - 1)) {
                line[line_len++] = ch;
            } else {
                line_len = 0;
            }
        }
    }
}

static void example_voice_module_rx_task(void *arg)
{
    uint8_t rx_buffer[64] = {0};
    uint8_t frame_buffer[5] = {0};
    size_t frame_pos = 0;

    (void)arg;
    ESP_LOGI(TAG, "Starting voice RX task on UART%d", EXAMPLE_VOICE_UART_NUM);

    while (1) {
        int bytes_read = voice_module_read_bytes(rx_buffer, sizeof(rx_buffer), 100);
        if (bytes_read <= 0) {
            continue;
        }

        example_send_voice_rx_json(rx_buffer, (size_t)bytes_read);

        for (int i = 0; i < bytes_read; i++) {
            uint8_t ch = rx_buffer[i];

            if (frame_pos == 0 && ch != 0xAA) {
                continue;
            }
            if (frame_pos == 1 && ch != 0x55) {
                frame_pos = (ch == 0xAA) ? 1 : 0;
                frame_buffer[0] = 0xAA;
                continue;
            }

            frame_buffer[frame_pos++] = ch;
            if (frame_pos < sizeof(frame_buffer)) {
                continue;
            }

            example_handle_voice_command_frame(frame_buffer, sizeof(frame_buffer));
            frame_pos = 0;
        }
    }
}

static void example_qt_telemetry_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "Starting Qt telemetry task on UART%d", EXAMPLE_QT_LINK_UART_NUM);

    while (1) {
        if (!s_qt_link_ready) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        example_env_state_t snapshot = {0};
        bool pump_on = false;
        bool fan_on = false;
        bool pest_lamp_on = false;
        bool auto_mode = true;
        uint8_t window_state = 0;
        uint8_t buzzer_mode = 0;
        char crop_text[192] = {0};
        char control_text[192] = {0};
        cJSON *root = NULL;
        cJSON *controls = NULL;

        example_state_snapshot(&snapshot);
        example_state_snapshot_runtime(&pump_on,
                                       &fan_on,
                                       &window_state,
                                       &pest_lamp_on,
                                       &buzzer_mode,
                                       crop_text,
                                       sizeof(crop_text),
                                       control_text,
                                       sizeof(control_text),
                                       NULL,
                                       0);
        if (example_lvgl_lock(100)) {
            auto_mode = example_lvgl_is_auto_mode();
            example_lvgl_unlock();
        }

        root = cJSON_CreateObject();
        controls = cJSON_CreateObject();
        if (root == NULL || controls == NULL) {
            cJSON_Delete(root);
            cJSON_Delete(controls);
            vTaskDelay(pdMS_TO_TICKS(EXAMPLE_QT_TELEMETRY_PERIOD_MS));
            continue;
        }

        cJSON_AddStringToObject(root, "type", "telemetry");
        cJSON_AddBoolToObject(root, "auto", auto_mode);
        if (snapshot.has_temperature) {
            cJSON_AddNumberToObject(root, "temperature", snapshot.temperature_c);
        }
        if (snapshot.has_humidity) {
            cJSON_AddNumberToObject(root, "humidity", snapshot.humidity_percent);
        }
        if (snapshot.has_light) {
            cJSON_AddNumberToObject(root, "light", snapshot.light_percent);
        }
        if (snapshot.has_soil_moisture) {
            cJSON_AddNumberToObject(root, "soil", snapshot.soil_moisture_percent);
        }
        if (snapshot.has_co2) {
            cJSON_AddNumberToObject(root, "co2", snapshot.co2_ppm);
        }
        if (snapshot.has_location && snapshot.location[0] != '\0') {
            cJSON_AddStringToObject(root, "location", snapshot.location);
        }
        if (snapshot.has_weather && snapshot.weather[0] != '\0') {
            cJSON_AddStringToObject(root, "weather", snapshot.weather);
        }
        if (crop_text[0] != '\0') {
            cJSON_AddStringToObject(root, "cropAdvice", crop_text);
        }
        if (control_text[0] != '\0') {
            cJSON_AddStringToObject(root, "controlAdvice", control_text);
        }

        cJSON_AddNumberToObject(controls, "pump", pump_on ? 1 : 0);
        cJSON_AddNumberToObject(controls, "fan", fan_on ? 1 : 0);
        cJSON_AddNumberToObject(controls, "window", window_state);
        cJSON_AddNumberToObject(controls, "buzzer", buzzer_mode);
        cJSON_AddNumberToObject(controls, "pestLamp", pest_lamp_on ? 1 : 0);
        cJSON_AddItemToObject(root, "controls", controls);
        controls = NULL;

        example_usb_send_json_object(root);
        cJSON_Delete(root);

        vTaskDelay(pdMS_TO_TICKS(EXAMPLE_QT_TELEMETRY_PERIOD_MS));
    }
}

static void example_wifi_location_task(void *arg)
{
    bool wifi_initialized = false;

    while (1) {
        wifi_location_info_t info = {0};
        esp_err_t ret = ESP_OK;

        if (!wifi_initialized) {
            if (example_lvgl_lock(100)) {
                example_lvgl_set_location(TEXT_CONNECTING_ROUTER, TEXT_DATE_SYNCING, false);
                example_lvgl_unlock();
            }

            ret = wifi_location_init();
            if (ret != ESP_OK) {
                ESP_LOGW(TAG, "WiFi location init failed: %s", esp_err_to_name(ret));
                if (example_lvgl_lock(100)) {
                    example_lvgl_set_location(TEXT_NO_WIFI, TEXT_DATE_SYNCING, false);
                    example_lvgl_unlock();
                }
                vTaskDelay(pdMS_TO_TICKS(5000));
                continue;
            }
            wifi_initialized = true;
        }

        ret = wifi_location_wait_connected(CONFIG_EXAMPLE_WIFI_CONNECT_TIMEOUT_MS);
        if (ret == ESP_OK) {
            ret = wifi_location_fetch(&info);
        }

        if (ret == ESP_OK && info.valid) {
            ESP_LOGI(TAG, "WiFi location: %s | %s", info.location, info.detail);

            if (info.has_coordinates) {
                char weather_text[24] = {0};
                esp_err_t weather_ret = weather_service_fetch(info.latitude,
                                                              info.longitude,
                                                              weather_text,
                                                              sizeof(weather_text));
                if (weather_ret == ESP_OK) {
                    if (example_lvgl_lock(100)) {
                        example_lvgl_set_weather(weather_text);
                        example_lvgl_unlock();
                    }
                    if (example_state_lock(100)) {
                        strlcpy(s_env_state.weather, weather_text, sizeof(s_env_state.weather));
                        s_env_state.has_weather = true;
                        example_state_unlock();
                    }
                } else {
                    ESP_LOGW(TAG, "Weather fetch failed: %s", esp_err_to_name(weather_ret));
                }
            }

            if (example_lvgl_lock(100)) {
                example_lvgl_set_location(info.location, info.detail, true);
                example_lvgl_unlock();
            }
            if (example_state_lock(100)) {
                strlcpy(s_env_state.location, info.location, sizeof(s_env_state.location));
                s_env_state.has_location = true;
                example_state_unlock();
            }
        } else {
            ESP_LOGW(TAG, "WiFi location failed: %s", esp_err_to_name(ret));
            ESP_LOGW(TAG, "WiFi location detail: %s", wifi_location_get_last_error_text());
            if (example_state_lock(100)) {
                s_env_state.has_location = false;
                example_state_unlock();
            }
            if (example_lvgl_lock(100)) {
                char date_text[32] = {0};
                wifi_location_get_date_text(date_text, sizeof(date_text));
                if (ret == ESP_ERR_TIMEOUT) {
                    example_lvgl_set_location(TEXT_WAIT_NETWORK, date_text, false);
                } else {
                    example_lvgl_set_location(TEXT_LOCATION_FAILED, date_text, false);
                }
                example_lvgl_unlock();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(CONFIG_EXAMPLE_WIFI_LOCATION_PERIOD_MS));
    }
}
void app_main(void)
{
    static lv_disp_draw_buf_t disp_buf; // contains internal graphic buffer(s) called draw buffer(s)
    static lv_disp_drv_t disp_drv;      // contains callback functions

    ESP_LOGI(TAG, "Turn off LCD backlight");
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_BK_LIGHT
    };
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));

    ESP_LOGI(TAG, "Initialize pest lamp output on GPIO%d", EXAMPLE_PIN_NUM_PEST_LAMP);
    gpio_config_t pest_lamp_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_PEST_LAMP,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&pest_lamp_gpio_config));
    gpio_set_level(EXAMPLE_PIN_NUM_PEST_LAMP, 0);
    s_pest_lamp_on = false;

    ESP_LOGI(TAG, "Initialize pump output on GPIO%d", EXAMPLE_PIN_NUM_PUMP);
    gpio_config_t pump_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_PUMP,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&pump_gpio_config));
    gpio_set_level(EXAMPLE_PIN_NUM_PUMP, 0);
    s_pump_on = false;

    ESP_LOGI(TAG, "Initialize fan output on GPIO%d", EXAMPLE_PIN_NUM_FAN);
    gpio_config_t fan_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_FAN,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&fan_gpio_config));
    gpio_set_level(EXAMPLE_PIN_NUM_FAN, 0);
    s_fan_on = false;

    ESP_LOGI(TAG, "Initialize buzzer PWM output on GPIO%d", EXAMPLE_PIN_NUM_BUZZER);
    ledc_timer_config_t buzzer_timer_config = {
        .speed_mode = EXAMPLE_BUZZER_LEDC_MODE,
        .duty_resolution = EXAMPLE_BUZZER_LEDC_DUTY_RES,
        .timer_num = EXAMPLE_BUZZER_LEDC_TIMER,
        .freq_hz = EXAMPLE_BUZZER_LOCUST_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&buzzer_timer_config));

    ledc_channel_config_t buzzer_channel_config = {
        .gpio_num = EXAMPLE_PIN_NUM_BUZZER,
        .speed_mode = EXAMPLE_BUZZER_LEDC_MODE,
        .channel = EXAMPLE_BUZZER_LEDC_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = EXAMPLE_BUZZER_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&buzzer_channel_config));
    example_set_buzzer_mode(0);

    ESP_LOGI(TAG, "Initialize window servo PWM output on GPIO%d", EXAMPLE_PIN_NUM_WINDOW_SERVO);
    ledc_timer_config_t window_timer_config = {
        .speed_mode = EXAMPLE_WINDOW_LEDC_MODE,
        .duty_resolution = EXAMPLE_WINDOW_LEDC_DUTY_RES,
        .timer_num = EXAMPLE_WINDOW_LEDC_TIMER,
        .freq_hz = EXAMPLE_WINDOW_SERVO_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&window_timer_config));

    ledc_channel_config_t window_channel_config = {
        .gpio_num = EXAMPLE_PIN_NUM_WINDOW_SERVO,
        .speed_mode = EXAMPLE_WINDOW_LEDC_MODE,
        .channel = EXAMPLE_WINDOW_LEDC_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = EXAMPLE_WINDOW_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&window_channel_config));
    example_set_window_state(0);

    ESP_LOGI(TAG, "Initialize SPI bus");
    spi_bus_config_t buscfg = {
        .sclk_io_num = EXAMPLE_PIN_NUM_SCLK,
        .mosi_io_num = EXAMPLE_PIN_NUM_MOSI,
        .miso_io_num = EXAMPLE_PIN_NUM_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = EXAMPLE_LCD_H_RES * 80 * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

    ESP_LOGI(TAG, "Install panel IO");
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = EXAMPLE_PIN_NUM_LCD_DC,
        .cs_gpio_num = EXAMPLE_PIN_NUM_LCD_CS,
        .pclk_hz = EXAMPLE_LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = EXAMPLE_LCD_CMD_BITS,
        .lcd_param_bits = EXAMPLE_LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 10,
        .on_color_trans_done = example_notify_lvgl_flush_ready,
        .user_ctx = &disp_drv,
    };
    // Attach the LCD to the SPI bus
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = EXAMPLE_PIN_NUM_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
#if CONFIG_EXAMPLE_LCD_CONTROLLER_ILI9341
    ESP_LOGI(TAG, "Install ILI9341 panel driver");
    ESP_ERROR_CHECK(esp_lcd_new_panel_ili9341(io_handle, &panel_config, &panel_handle));
#elif CONFIG_EXAMPLE_LCD_CONTROLLER_GC9A01
    ESP_LOGI(TAG, "Install GC9A01 panel driver");
    ESP_ERROR_CHECK(esp_lcd_new_panel_gc9a01(io_handle, &panel_config, &panel_handle));
#endif

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
#if CONFIG_EXAMPLE_LCD_CONTROLLER_GC9A01
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, true));
#endif
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_handle, true, false));

    // user can flush pre-defined pattern to the screen before we turn on the screen or backlight
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

#if CONFIG_EXAMPLE_LCD_TOUCH_ENABLED
    esp_lcd_panel_io_handle_t tp_io_handle = NULL;
#if CONFIG_EXAMPLE_LCD_TOUCH_CONTROLLER_STMPE610
    esp_lcd_panel_io_spi_config_t tp_io_config = ESP_LCD_TOUCH_IO_SPI_STMPE610_CONFIG(EXAMPLE_PIN_NUM_TOUCH_CS);
#elif CONFIG_EXAMPLE_LCD_TOUCH_CONTROLLER_XPT2046
    esp_lcd_panel_io_spi_config_t tp_io_config = ESP_LCD_TOUCH_IO_SPI_XPT2046_CONFIG(EXAMPLE_PIN_NUM_TOUCH_CS);
#endif
    // Attach the TOUCH to the SPI bus
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &tp_io_config, &tp_io_handle));

    esp_lcd_touch_config_t tp_cfg = {
        .x_max = EXAMPLE_LCD_H_RES,
        .y_max = EXAMPLE_LCD_V_RES,
        .rst_gpio_num = -1,
        .int_gpio_num = -1,
        .flags = {
            .swap_xy = 0,
            /* 鏍规嵁鍥涜娴嬭瘯缁撴灉淇瑙︽懜鏂瑰悜锛氬綋鍓嶉渶瑕佸悓鏃堕暅鍍?X/Y */
            .mirror_x = 1,
            .mirror_y = 1,
        },
    };

    esp_err_t touch_ret = ESP_FAIL;

#if CONFIG_EXAMPLE_LCD_TOUCH_CONTROLLER_STMPE610
    ESP_LOGI(TAG, "Initialize touch controller STMPE610");
    touch_ret = esp_lcd_touch_new_spi_stmpe610(tp_io_handle, &tp_cfg, &tp);
#elif CONFIG_EXAMPLE_LCD_TOUCH_CONTROLLER_XPT2046
    ESP_LOGI(TAG, "Initialize touch controller XPT2046");
    touch_ret = esp_lcd_touch_new_spi_xpt2046(tp_io_handle, &tp_cfg, &tp);
#endif

    /* 瀵瑰垵瀛﹁皟璇曟洿鍙嬪ソ锛氬鏋滆Е鎽歌姱鐗囨病鎺ュソ锛屼笉璁╂暣鏈虹洿鎺ュ穿鎺?*/
    if (touch_ret == ESP_OK) {
        s_touch_available = true;
        ESP_LOGI(TAG, "Touch controller initialized successfully");
    } else {
        tp = NULL;
        s_touch_available = false;
        ESP_LOGW(TAG, "Touch init failed, display will continue without touch");
        ESP_LOGW(TAG, "Please check touch model and wiring: T_CS/T_CLK/T_DIN/T_DO");
    }
#endif // CONFIG_EXAMPLE_LCD_TOUCH_ENABLED

    ESP_LOGI(TAG, "Turn on LCD backlight");
    gpio_set_level(EXAMPLE_PIN_NUM_BK_LIGHT, EXAMPLE_LCD_BK_LIGHT_ON_LEVEL);

    ESP_LOGI(TAG, "Initialize DHT11 on GPIO%d", EXAMPLE_PIN_NUM_DHT11);
    esp_err_t dht11_init_ret = dht11_init(EXAMPLE_PIN_NUM_DHT11);
    if (dht11_init_ret != ESP_OK) {
        ESP_LOGW(TAG, "DHT11 init on GPIO%d failed: %s", EXAMPLE_PIN_NUM_DHT11, esp_err_to_name(dht11_init_ret));
    }

    ESP_LOGI(TAG, "Initialize light sensor on GPIO%d", EXAMPLE_PIN_NUM_LIGHT_ADC);
    esp_err_t light_sensor_init_ret = light_sensor_init(EXAMPLE_PIN_NUM_LIGHT_ADC);
    if (light_sensor_init_ret != ESP_OK) {
        ESP_LOGW(TAG, "Light sensor init on GPIO%d failed: %s",
                 EXAMPLE_PIN_NUM_LIGHT_ADC, esp_err_to_name(light_sensor_init_ret));
    }

    ESP_LOGI(TAG, "Initialize soil moisture on GPIO%d", EXAMPLE_PIN_NUM_SOIL_ADC);
    esp_err_t soil_moisture_init_ret = soil_moisture_init(EXAMPLE_PIN_NUM_SOIL_ADC);
    if (soil_moisture_init_ret != ESP_OK) {
        ESP_LOGW(TAG, "Soil moisture init on GPIO%d failed: %s",
                 EXAMPLE_PIN_NUM_SOIL_ADC, esp_err_to_name(soil_moisture_init_ret));
    }

    ESP_LOGI(TAG, "Initialize CO2 sensor on UART%d RX=GPIO%d (receive only)",
             EXAMPLE_CO2_UART_NUM, EXAMPLE_PIN_NUM_CO2_RX);
    esp_err_t co2_sensor_init_ret = co2_sensor_init(EXAMPLE_CO2_UART_NUM,
                                                    EXAMPLE_PIN_NUM_CO2_RX);
    esp_err_t voice_module_init_ret = voice_module_init(EXAMPLE_VOICE_UART_NUM,
                                                        EXAMPLE_PIN_NUM_VOICE_TX,
                                                        EXAMPLE_PIN_NUM_VOICE_RX);
    if (voice_module_init_ret != ESP_OK) {
        ESP_LOGW(TAG, "Voice module init failed: %s", esp_err_to_name(voice_module_init_ret));
    }
    if (co2_sensor_init_ret != ESP_OK) {
        ESP_LOGW(TAG, "CO2 sensor init failed: %s", esp_err_to_name(co2_sensor_init_ret));
    }

    ESP_LOGI(TAG, "Initialize LVGL library");
    lv_init();
    // alloc draw buffers used by LVGL
    // it's recommended to choose the size of the draw buffer(s) to be at least 1/10 screen sized
    lv_color_t *buf1 = heap_caps_malloc(EXAMPLE_LCD_H_RES * 20 * sizeof(lv_color_t), MALLOC_CAP_DMA);
    assert(buf1);
    lv_color_t *buf2 = heap_caps_malloc(EXAMPLE_LCD_H_RES * 20 * sizeof(lv_color_t), MALLOC_CAP_DMA);
    assert(buf2);
    // initialize LVGL draw buffers
    lv_disp_draw_buf_init(&disp_buf, buf1, buf2, EXAMPLE_LCD_H_RES * 20);

    ESP_LOGI(TAG, "Register display driver to LVGL");
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = EXAMPLE_LCD_H_RES;
    disp_drv.ver_res = EXAMPLE_LCD_V_RES;
    disp_drv.flush_cb = example_lvgl_flush_cb;
    disp_drv.drv_update_cb = example_lvgl_port_update_callback;
    disp_drv.draw_buf = &disp_buf;
    disp_drv.user_data = panel_handle;
    lv_disp_t *disp = lv_disp_drv_register(&disp_drv);

    ESP_LOGI(TAG, "Install LVGL tick timer");
    // Tick interface for LVGL (using esp_timer to generate 2ms periodic event)
    const esp_timer_create_args_t lvgl_tick_timer_args = {
        .callback = &example_increase_lvgl_tick,
        .name = "lvgl_tick"
    };
    esp_timer_handle_t lvgl_tick_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_tick_timer, EXAMPLE_LVGL_TICK_PERIOD_MS * 1000));

#if CONFIG_EXAMPLE_LCD_TOUCH_ENABLED
    /* 鍙湁瑙︽懜鑺墖鍒濆鍖栨垚鍔熷悗锛屾墠鍚?LVGL 娉ㄥ唽瑙︽懜杈撳叆璁惧 */
    if (s_touch_available && tp != NULL) {
        static lv_indev_drv_t indev_drv;    // Input device driver (Touch)
        lv_indev_drv_init(&indev_drv);
        indev_drv.type = LV_INDEV_TYPE_POINTER;
        indev_drv.disp = disp;
        indev_drv.read_cb = example_lvgl_touch_cb;
        indev_drv.user_data = tp;

        lv_indev_drv_register(&indev_drv);
    }
#endif

    lvgl_mux = xSemaphoreCreateRecursiveMutex();
    assert(lvgl_mux);
    state_mux = xSemaphoreCreateMutex();
    assert(state_mux);
    example_state_store_advice_text("Waiting for stable sensor data",
                                    "Keep WiFi on and collect all data",
                                    "medium");

    ESP_LOGI(TAG, "Create LVGL task");
    xTaskCreate(example_lvgl_port_task, "LVGL", EXAMPLE_LVGL_TASK_STACK_SIZE, NULL, EXAMPLE_LVGL_TASK_PRIORITY, NULL);

    ESP_LOGI(TAG, "Display LVGL Meter Widget");
    // Lock the mutex due to the LVGL APIs are not thread-safe
    if (example_lvgl_lock(-1)) {
        example_lvgl_demo_ui(disp);
        example_lvgl_set_control_change_callback(example_control_changed);
        // Release the mutex
        example_lvgl_unlock();
    }

#if EXAMPLE_ENABLE_QT_COM_LINK
    if (uart_is_driver_installed(EXAMPLE_QT_LINK_UART_NUM)) {
        s_qt_link_ready = true;
        ESP_LOGI(TAG, "Qt COM link ready on UART%d", EXAMPLE_QT_LINK_UART_NUM);
    } else {
        esp_err_t qt_uart_ret = uart_driver_install(EXAMPLE_QT_LINK_UART_NUM, 2048, 2048, 0, NULL, 0);
        if (qt_uart_ret == ESP_OK) {
            s_qt_link_ready = true;
            ESP_LOGI(TAG, "Qt COM link driver installed on UART%d", EXAMPLE_QT_LINK_UART_NUM);
        } else {
            s_qt_link_ready = false;
            ESP_LOGW(TAG, "Qt COM link disabled: %s", esp_err_to_name(qt_uart_ret));
        }
    }
#if EXAMPLE_QT_COM_SILENCE_LOGS
    if (s_qt_link_ready && EXAMPLE_QT_LINK_UART_NUM == UART_NUM_0) {
        esp_log_level_set("*", ESP_LOG_NONE);
    }
#endif
#else
    s_qt_link_ready = false;
    ESP_LOGI(TAG, "Qt COM link disabled");
#endif

    xTaskCreate(example_voice_module_rx_task,
                "voice_rx",
                EXAMPLE_VOICE_RX_TASK_STACK_SIZE,
                NULL,
                EXAMPLE_VOICE_RX_TASK_PRIORITY,
                NULL);

    xTaskCreate(example_dht11_task,
                "dht11",
                EXAMPLE_DHT11_TASK_STACK_SIZE,
                NULL,
                EXAMPLE_DHT11_TASK_PRIORITY,
                NULL);

    xTaskCreate(example_light_sensor_task,
                "light",
                EXAMPLE_LIGHT_TASK_STACK_SIZE,
                NULL,
                EXAMPLE_LIGHT_TASK_PRIORITY,
                NULL);

    xTaskCreate(example_soil_moisture_task,
                "soil",
                EXAMPLE_SOIL_TASK_STACK_SIZE,
                NULL,
                EXAMPLE_SOIL_TASK_PRIORITY,
                NULL);

    if (co2_sensor_init_ret == ESP_OK) {
        xTaskCreate(example_co2_task,
                    "co2",
                    EXAMPLE_CO2_TASK_STACK_SIZE,
                    NULL,
                    EXAMPLE_CO2_TASK_PRIORITY,
                    NULL);
    }

    xTaskCreate(example_wifi_location_task,
                "wifi_loc",
                EXAMPLE_WIFI_TASK_STACK_SIZE,
                NULL,
                EXAMPLE_WIFI_TASK_PRIORITY,
                NULL);

    xTaskCreate(example_ai_analysis_task,
                "crop_ai",
                EXAMPLE_AI_TASK_STACK_SIZE,
                NULL,
                EXAMPLE_AI_TASK_PRIORITY,
                NULL);

    if (s_qt_link_ready) {
        xTaskCreate(example_qt_link_task,
                    "qt_link",
                    EXAMPLE_QT_LINK_TASK_STACK_SIZE,
                    NULL,
                    EXAMPLE_QT_LINK_TASK_PRIORITY,
                    NULL);

        xTaskCreate(example_qt_telemetry_task,
                    "qt_tx",
                    EXAMPLE_QT_TELEMETRY_TASK_STACK_SIZE,
                    NULL,
                    EXAMPLE_QT_TELEMETRY_TASK_PRIORITY,
                    NULL);
    }
}
