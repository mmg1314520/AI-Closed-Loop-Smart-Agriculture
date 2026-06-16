#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "lvgl.h"
#include "lvgl_demo_ui.h"

extern lv_font_t top_cn_font;

#define PAGE_DATA 0
#define PAGE_CONTROL 1
#define PAGE_COUNT 2
#define CONTROL_COUNT 5

static const char *TEXT_LOCATING = "\xE5\xAE\x9A\xE4\xBD\x8D\xE4\xB8\xAD\x2E\x2E\x2E";
static const char *TEXT_WEATHER_PENDING = "\xE5\xA4\xA9\xE6\xB0\x94\xE4\xB8\xAD";
static const char *TEXT_NEXT_PAGE = "\xE4\xB8\x8B\xE4\xB8\x80\xE9\xA1\xB5";
static const char *TEXT_PREV_PAGE = "\xE4\xB8\x8A\xE4\xB8\x80\xE9\xA1\xB5";
static const char *TEXT_CROP_ADVICE_TITLE = "\xE8\xB1\x86\xE5\x8C\x85\xE5\x88\x86\xE6\x9E\x90";
static const char *TEXT_CONTROL_ADVICE_TITLE = "\xE8\xB1\x86\xE5\x8C\x85\xE5\xBB\xBA\xE8\xAE\xAE";
static const char *TEXT_SOIL_DRY = "\xE5\x9C\x9F\xE5\xA3\xA4\xE5\x81\x8F\xE5\xB9\xB2\xE6\x97\xB1\xEF\xBC\x8C\xE8\xAF\xB7\xE5\x8F\x8A\xE6\x97\xB6\xE8\xA1\xA5\xE6\xB0\xB4";
static const char *TEXT_SOIL_WET = "\xE5\x9C\x9F\xE5\xA3\xA4\xE6\xB9\xBF\xE5\xBA\xA6\xE5\x81\x8F\xE9\xAB\x98\xEF\xBC\x8C\xE6\xB3\xA8\xE6\x84\x8F\xE6\x8E\x92\xE6\xB0\xB4";
static const char *TEXT_SOIL_OK = "\xE5\x9C\x9F\xE5\xA3\xA4\xE6\xB9\xBF\xE5\xBA\xA6\xE9\x80\x82\xE4\xB8\xAD\xEF\xBC\x8C\xE7\xBB\xA7\xE7\xBB\xAD\xE4\xBF\x9D\xE6\x8C\x81";
static const char *TEXT_LIGHT_LOW = "\xE5\x85\x89\xE7\x85\xA7\xE5\x81\x8F\xE5\xBC\xB1\xEF\xBC\x8C\xE5\x8F\xAF\xE8\x80\x83\xE8\x99\x91\xE8\xA1\xA5\xE5\x85\x89";
static const char *TEXT_CO2_HIGH = "\x43\x4F\x32\xE5\x81\x8F\xE9\xAB\x98\xEF\xBC\x8C\xE5\xBB\xBA\xE8\xAE\xAE\xE9\x80\x9A\xE9\xA3\x8E";
static const char *TEXT_ENV_OK = "\xE7\x8E\xAF\xE5\xA2\x83\xE7\xA8\xB3\xE5\xAE\x9A\xEF\xBC\x8C\xE9\x80\x82\xE5\x90\x88\xE5\xBD\x93\xE5\x89\x8D\xE4\xBD\x9C\xE7\x89\xA9";
static const char *TEXT_CTRL_IDLE = "\xE8\xAE\xBE\xE5\xA4\x87\xE5\xBE\x85\xE6\x9C\xBA\xEF\xBC\x8C\xE5\xBB\xBA\xE8\xAE\xAE\xE6\x8C\x89\xE9\x9C\x80\xE6\x8E\xA7\xE5\x88\xB6";
static const char *TEXT_AUTO_MODE = "\xE8\x87\xAA\xE5\x8A\xA8\xE6\xA8\xA1\xE5\xBC\x8F";
static const char *TEXT_MANUAL_MODE = "\xE6\x89\x8B\xE5\x8A\xA8\xE6\xA8\xA1\xE5\xBC\x8F";
static const char *TEXT_TEMP_LABEL = "\xE6\xB8\xA9\xE5\xBA\xA6";
static const char *TEXT_HUMIDITY_LABEL = "\xE6\xB9\xBF\xE5\xBA\xA6";
static const char *TEXT_LIGHT_LABEL = "\xE5\x85\x89\xE7\x85\xA7";
static const char *TEXT_SOIL_LABEL = "\xE5\x9C\x9F\xE5\xA3\xA4";
static const char *TEXT_CO2_LABEL = "\x43\x4F\xE2\x82\x82";
typedef enum {
    WEATHER_NEUTRAL = 0,
    WEATHER_SUNNY,
    WEATHER_CLOUDY,
    WEATHER_RAINY,
} weather_state_t;

typedef struct {
    example_control_id_t id;
    const char *name;
    const char *active_advice;
    uint32_t accent_hex;
    const char * const *state_texts;
    uint8_t state_count;
    lv_obj_t *button;
    lv_obj_t *state_label;
    uint8_t state;
} control_item_t;

static const char * const CONTROL_BINARY_STATES[] = {
    "\xE5\x85\xB3",
    "\xE5\xBC\x80",
};

static const char * const CONTROL_BUZZER_STATES[] = {
    "\xE5\x85\xB3",
    "\xE8\x9D\x97\xE8\x99\xAB",
    "\xE8\x8F\x9C\xE9\x9D\x92\xE8\x99\xAB",
};

static const char * const CONTROL_WINDOW_STATES[] = {
    "\xE5\x85\xB3\xE9\x97\xAD",
    "\xE5\x8D\x8A\xE5\xBC\x80",
    "\xE5\x85\xA8\xE5\xBC\x80",
};

static lv_obj_t *g_pages[PAGE_COUNT] = {0};
static lv_obj_t *g_header_time_label[PAGE_COUNT] = {0};
static lv_obj_t *g_header_location_label[PAGE_COUNT] = {0};
static lv_obj_t *g_header_weather_label[PAGE_COUNT] = {0};
static lv_obj_t *g_weather_sun_icon[PAGE_COUNT] = {0};
static lv_obj_t *g_weather_cloud_icon[PAGE_COUNT] = {0};
static lv_obj_t *g_weather_rain_icon[PAGE_COUNT] = {0};
static lv_obj_t *g_temp_value_label = NULL;
static lv_obj_t *g_humidity_value_label = NULL;
static lv_obj_t *g_light_value_label = NULL;
static lv_obj_t *g_soil_value_label = NULL;
static lv_obj_t *g_co2_value_label = NULL;
static lv_obj_t *g_crop_advice_label = NULL;
static lv_obj_t *g_control_advice_label = NULL;
static lv_obj_t *g_mode_button[PAGE_COUNT] = {0};
static lv_obj_t *g_mode_label[PAGE_COUNT] = {0};
static control_item_t g_controls[CONTROL_COUNT] = {
    {.id = EXAMPLE_CONTROL_PUMP, .name = "\xE6\xB0\xB4\xE6\xB3\xB5", .active_advice = "\xE6\xB0\xB4\xE6\xB3\xB5\xE5\xB7\xB2\xE5\xBC\x80\xE5\x90\xAF\xEF\xBC\x8C\xE6\xB3\xA8\xE6\x84\x8F\xE8\xA7\x82\xE5\xAF\x9F\xE5\x9C\x9F\xE5\xA3\xA4\xE5\x8F\x98\xE5\x8C\x96", .accent_hex = 0x3F9BFF, .state_texts = CONTROL_BINARY_STATES, .state_count = 2},
    {.id = EXAMPLE_CONTROL_FAN, .name = "\xE9\xA3\x8E\xE6\x89\x87", .active_advice = "\xE9\xA3\x8E\xE6\x89\x87\xE5\xB7\xB2\xE5\xBC\x80\xE5\x90\xAF\xEF\xBC\x8C\xE9\x80\x82\xE5\x90\x88\xE5\xBD\x93\xE5\x89\x8D\xE9\x80\x9A\xE9\xA3\x8E", .accent_hex = 0x4CBF9D, .state_texts = CONTROL_BINARY_STATES, .state_count = 2},
    {.id = EXAMPLE_CONTROL_BUZZER, .name = "\xE8\x9C\x82\xE9\xB8\xA3\xE5\x99\xA8", .active_advice = "\xE8\x9C\x82\xE9\xB8\xA3\xE5\x99\xA8\xE5\x8F\xAF\xE5\x9C\xA8\xE8\x9D\x97\xE8\x99\xAB\xE4\xB8\x8E\xE8\x8F\x9C\xE9\x9D\x92\xE8\x99\xAB\xE6\xA8\xA1\xE5\xBC\x8F\xE9\x97\xB4\xE5\x88\x87\xE6\x8D\xA2", .accent_hex = 0xF2A84A, .state_texts = CONTROL_BUZZER_STATES, .state_count = 3},
    {.id = EXAMPLE_CONTROL_WINDOW, .name = "\xE5\xA4\xA9\xE7\xAA\x97", .active_advice = "\xE5\xA4\xA9\xE7\xAA\x97\xE5\x8F\xAF\xE5\x9C\xA8\xE5\x85\xB3\xE9\x97\xAD\xE3\x80\x81\xE5\x8D\x8A\xE5\xBC\x80\xE4\xB8\x8E\xE5\x85\xA8\xE5\xBC\x80\xE4\xB9\x8B\xE9\x97\xB4\xE8\xB0\x83\xE8\x8A\x82", .accent_hex = 0x79B85D, .state_texts = CONTROL_WINDOW_STATES, .state_count = 3},
    {.id = EXAMPLE_CONTROL_PEST_LAMP, .name = "\xE8\xAF\xB1\xE8\x99\xAB\xE7\x81\xAF", .active_advice = "\xE8\xAF\xB1\xE8\x99\xAB\xE7\x81\xAF\xE5\xB7\xB2\xE5\xBC\x80\xE5\x90\xAF\xEF\xBC\x8C\xE5\x8F\xAF\xE6\x8C\x81\xE7\xBB\xAD\xE8\xAF\xB1\xE6\x8D\x95\xE5\xA4\x9C\xE9\x97\xB4\xE5\xAE\xB3\xE8\x99\xAB", .accent_hex = 0x8E67D9, .state_texts = CONTROL_BINARY_STATES, .state_count = 2},
};

static char g_location_text[48] = {0};
static char g_weather_text[24] = {0};
static int g_temperature_c = 0;
static int g_humidity_percent = 0;
static int g_light_percent = 0;
static int g_soil_percent = 0;
static uint16_t g_co2_ppm = 0;
static bool g_temp_valid = false;
static bool g_humidity_valid = false;
static bool g_light_valid = false;
static bool g_soil_valid = false;
static bool g_co2_valid = false;
static bool g_auto_mode = false;
static weather_state_t g_weather_state = WEATHER_NEUTRAL;
static bool g_ai_crop_advice_active = false;
static bool g_ai_control_advice_active = false;
static example_control_change_cb_t g_control_change_cb = NULL;

static void update_control_advice(void);
static void refresh_control_button(control_item_t *item);
static void refresh_mode_buttons(void);
static void refresh_control_interactivity(void);

static const lv_font_t *get_cn_font(void)
{
    return &top_cn_font;
}

void example_lvgl_set_control_change_callback(example_control_change_cb_t callback)
{
    g_control_change_cb = callback;
}

bool example_lvgl_is_auto_mode(void)
{
    return g_auto_mode;
}

void example_lvgl_set_auto_mode(bool auto_mode)
{
    if (g_auto_mode == auto_mode) {
        return;
    }

    g_auto_mode = auto_mode;
    refresh_mode_buttons();
    refresh_control_interactivity();
    update_control_advice();
}

static control_item_t *find_control_item(example_control_id_t control_id)
{
    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        if (g_controls[i].id == control_id) {
            return &g_controls[i];
        }
    }

    return NULL;
}

static void set_control_item_state(control_item_t *item, uint8_t new_state, bool notify)
{
    if (item == NULL) {
        return;
    }

    if (new_state >= item->state_count) {
        new_state = 0;
    }

    if (item->state == new_state) {
        return;
    }

    item->state = new_state;
    refresh_control_button(item);
    if (notify && g_control_change_cb != NULL) {
        g_control_change_cb(item->id, item->state);
    }
    update_control_advice();
}

void example_lvgl_set_control_state(example_control_id_t control_id, uint8_t state)
{
    control_item_t *item = find_control_item(control_id);
    if (item == NULL) {
        return;
    }

    if (state >= item->state_count) {
        state = 0;
    }

    if (item->state == state) {
        return;
    }

    item->state = state;
    refresh_control_button(item);
    update_control_advice();
}

static void apply_cn_font(lv_obj_t *obj, lv_color_t color)
{
    lv_obj_set_style_text_font(obj, get_cn_font(), 0);
    lv_obj_set_style_text_color(obj, color, 0);
}

static void style_card(lv_obj_t *obj, lv_color_t accent)
{
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(obj, 9, 0);
    lv_obj_set_style_bg_color(obj, lv_color_mix(accent, lv_color_white(), 28), 0);
    lv_obj_set_style_bg_grad_color(obj, lv_color_mix(accent, lv_color_white(), 10), 0);
    lv_obj_set_style_bg_grad_dir(obj, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_90, 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_border_color(obj, lv_color_mix(accent, lv_color_white(), 120), 0);
    lv_obj_set_style_shadow_width(obj, 10, 0);
    lv_obj_set_style_shadow_color(obj, lv_color_mix(accent, lv_color_white(), 48), 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_30, 0);
    lv_obj_set_style_pad_all(obj, 6, 0);
}

static lv_obj_t *create_sensor_card(lv_obj_t *parent,
                                    lv_coord_t x,
                                    lv_coord_t y,
                                    lv_coord_t w,
                                    lv_coord_t h,
                                    const char *text,
                                    lv_color_t accent)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, w, h);
    lv_obj_align(card, LV_ALIGN_TOP_LEFT, x, y);
    style_card(card, accent);

    lv_obj_t *text_label = lv_label_create(card);
    lv_obj_set_width(text_label, w - 12);
    lv_label_set_long_mode(text_label, LV_LABEL_LONG_WRAP);
    lv_label_set_text(text_label, text);
    apply_cn_font(text_label, lv_color_mix(accent, lv_color_hex(0x183C2D), 145));
    lv_obj_center(text_label);

    return text_label;
}

static lv_obj_t *create_advice_box(lv_obj_t *parent,
                                   lv_coord_t y,
                                   const char *title,
                                   lv_obj_t **out_body_label)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_set_size(box, 220, 92);
    lv_obj_align(box, LV_ALIGN_TOP_LEFT, 10, y);
    style_card(box, lv_color_hex(0x6BAE75));

    lv_obj_t *title_label = lv_label_create(box);
    lv_label_set_text(title_label, title);
    apply_cn_font(title_label, lv_color_hex(0x274735));
    lv_obj_align(title_label, LV_ALIGN_TOP_LEFT, 0, -2);

    lv_obj_t *body_label = lv_label_create(box);
    lv_obj_set_width(body_label, 206);
    lv_label_set_long_mode(body_label, LV_LABEL_LONG_WRAP);
    lv_label_set_text(body_label, TEXT_ENV_OK);
    apply_cn_font(body_label, lv_color_hex(0x456554));
    lv_obj_align(body_label, LV_ALIGN_TOP_LEFT, 0, 20);

    if (out_body_label != NULL) {
        *out_body_label = body_label;
    }

    return box;
}

static void set_icon_visible(lv_obj_t *obj, bool visible)
{
    if (obj == NULL) {
        return;
    }

    if (visible) {
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

static lv_obj_t *create_sun_icon(lv_obj_t *parent)
{
    lv_obj_t *root = lv_obj_create(parent);
    lv_obj_set_size(root, 28, 28);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(root, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(root, 0, 0);
    lv_obj_set_style_pad_all(root, 0, 0);

    lv_obj_t *core = lv_obj_create(root);
    lv_obj_set_size(core, 14, 14);
    lv_obj_center(core);
    lv_obj_clear_flag(core, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(core, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(core, lv_color_hex(0xFDBA4D), 0);
    lv_obj_set_style_border_width(core, 0, 0);

    const lv_coord_t rays[4][2] = {
        {12, 0}, {12, 24}, {0, 12}, {24, 12},
    };
    for (int i = 0; i < 4; i++) {
        lv_obj_t *ray = lv_obj_create(root);
        lv_obj_set_size(ray, (i < 2) ? 4 : 2, (i < 2) ? 2 : 4);
        lv_obj_align(ray, LV_ALIGN_TOP_LEFT, rays[i][0], rays[i][1]);
        lv_obj_clear_flag(ray, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(ray, 2, 0);
        lv_obj_set_style_bg_color(ray, lv_color_hex(0xFDBA4D), 0);
        lv_obj_set_style_border_width(ray, 0, 0);
    }

    return root;
}

static lv_obj_t *create_cloud_icon(lv_obj_t *parent, bool with_rain)
{
    lv_obj_t *root = lv_obj_create(parent);
    lv_obj_set_size(root, 30, 24);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(root, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(root, 0, 0);
    lv_obj_set_style_pad_all(root, 0, 0);

    lv_obj_t *circle_a = lv_obj_create(root);
    lv_obj_set_size(circle_a, 12, 12);
    lv_obj_align(circle_a, LV_ALIGN_TOP_LEFT, 2, 7);
    lv_obj_clear_flag(circle_a, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(circle_a, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(circle_a, lv_color_hex(0xD8E2EA), 0);
    lv_obj_set_style_border_width(circle_a, 0, 0);

    lv_obj_t *circle_b = lv_obj_create(root);
    lv_obj_set_size(circle_b, 14, 14);
    lv_obj_align(circle_b, LV_ALIGN_TOP_LEFT, 10, 3);
    lv_obj_clear_flag(circle_b, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(circle_b, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(circle_b, lv_color_hex(0xD8E2EA), 0);
    lv_obj_set_style_border_width(circle_b, 0, 0);

    lv_obj_t *base = lv_obj_create(root);
    lv_obj_set_size(base, 22, 9);
    lv_obj_align(base, LV_ALIGN_TOP_LEFT, 4, 12);
    lv_obj_clear_flag(base, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(base, 4, 0);
    lv_obj_set_style_bg_color(base, lv_color_hex(0xD8E2EA), 0);
    lv_obj_set_style_border_width(base, 0, 0);

    if (with_rain) {
        for (int i = 0; i < 3; i++) {
            lv_obj_t *drop = lv_obj_create(root);
            lv_obj_set_size(drop, 2, 6);
            lv_obj_align(drop, LV_ALIGN_TOP_LEFT, 8 + i * 6, 18);
            lv_obj_clear_flag(drop, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_radius(drop, 2, 0);
            lv_obj_set_style_bg_color(drop, lv_color_hex(0x58A7FF), 0);
            lv_obj_set_style_border_width(drop, 0, 0);
        }
    }

    return root;
}

static void update_weather_icons(void)
{
    for (uint8_t i = 0; i < PAGE_COUNT; i++) {
        set_icon_visible(g_weather_sun_icon[i], g_weather_state == WEATHER_SUNNY);
        set_icon_visible(g_weather_cloud_icon[i], g_weather_state == WEATHER_CLOUDY || g_weather_state == WEATHER_NEUTRAL);
        set_icon_visible(g_weather_rain_icon[i], g_weather_state == WEATHER_RAINY);
    }
}

static void refresh_mode_buttons(void)
{
    const char *text = g_auto_mode ? TEXT_AUTO_MODE : TEXT_MANUAL_MODE;

    for (uint8_t i = 0; i < PAGE_COUNT; i++) {
        if (g_mode_button[i] == NULL || g_mode_label[i] == NULL) {
            continue;
        }

        lv_label_set_text(g_mode_label[i], text);
        lv_obj_set_style_bg_color(g_mode_button[i],
                                  g_auto_mode ? lv_color_hex(0x5FAF69) : lv_color_hex(0xD8EDE2),
                                  0);
        apply_cn_font(g_mode_label[i], g_auto_mode ? lv_color_white() : lv_color_hex(0x335643));
    }
}

static void refresh_control_interactivity(void)
{
    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        if (g_controls[i].button == NULL) {
            continue;
        }

        if (g_auto_mode) {
            lv_obj_add_state(g_controls[i].button, LV_STATE_DISABLED);
            lv_obj_clear_flag(g_controls[i].button, LV_OBJ_FLAG_CLICKABLE);
        } else {
            lv_obj_clear_state(g_controls[i].button, LV_STATE_DISABLED);
            lv_obj_add_flag(g_controls[i].button, LV_OBJ_FLAG_CLICKABLE);
        }
    }
}

static void update_crop_advice(void)
{
    const char *text = TEXT_ENV_OK;

    if (g_ai_crop_advice_active) {
        return;
    }

    if (g_soil_valid && g_soil_percent < 35) {
        text = TEXT_SOIL_DRY;
    } else if (g_soil_valid && g_soil_percent > 80) {
        text = TEXT_SOIL_WET;
    } else if (g_light_valid && g_light_percent < 30) {
        text = TEXT_LIGHT_LOW;
    } else if (g_co2_valid && g_co2_ppm > 1200) {
        text = TEXT_CO2_HIGH;
    } else if (g_soil_valid) {
        text = TEXT_SOIL_OK;
    }

    if (g_crop_advice_label != NULL) {
        lv_label_set_text(g_crop_advice_label, text);
    }
}

static void update_control_advice(void)
{
    const char *text = TEXT_CTRL_IDLE;

    if (g_ai_control_advice_active) {
        return;
    }

    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        if (g_controls[i].state != 0) {
            text = g_controls[i].active_advice;
            break;
        }
    }

    if (g_control_advice_label != NULL) {
        lv_label_set_text(g_control_advice_label, text);
    }
}

static void refresh_control_button(control_item_t *item)
{
    if (item == NULL || item->button == NULL || item->state_label == NULL) {
        return;
    }

    lv_color_t accent = lv_color_hex(item->accent_hex);
    const char *state_text = item->state_texts[item->state];

    lv_label_set_text_fmt(item->state_label,
                          "%s\xEF\xBC\x9A%s",
                          item->name,
                          state_text);
    apply_cn_font(item->state_label,
                  item->state != 0 ? lv_color_mix(accent, lv_color_hex(0x163A2C), 165)
                           : lv_color_mix(accent, lv_color_hex(0x274735), 135));
    lv_obj_set_style_bg_color(item->button,
                              item->state != 0 ? lv_color_mix(accent, lv_color_white(), 28)
                                       : lv_color_mix(accent, lv_color_white(), 10),
                              0);
    lv_obj_set_style_bg_grad_color(item->button,
                                   item->state != 0 ? lv_color_mix(accent, lv_color_white(), 12)
                                            : lv_color_mix(accent, lv_color_white(), 40),
                                   0);
    lv_obj_set_style_bg_grad_dir(item->button, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_border_width(item->button, 1, 0);
    lv_obj_set_style_border_color(item->button,
                                  item->state != 0 ? lv_color_mix(accent, lv_color_white(), 120)
                                           : lv_color_mix(accent, lv_color_white(), 90),
                                  0);
    lv_obj_set_style_shadow_width(item->button, 10, 0);
    lv_obj_set_style_shadow_color(item->button, lv_color_mix(accent, lv_color_white(), 52), 0);
    lv_obj_set_style_shadow_opa(item->button, item->state != 0 ? LV_OPA_30 : LV_OPA_20, 0);
    lv_obj_set_style_bg_opa(item->button,
                            item->state != 0 ? LV_OPA_90 : LV_OPA_80,
                              0);
}

static void show_page(uint8_t page_index)
{
    for (uint8_t i = 0; i < PAGE_COUNT; i++) {
        if (g_pages[i] == NULL) {
            continue;
        }

        if (i == page_index) {
            lv_obj_clear_flag(g_pages[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(g_pages[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void page_button_event_cb(lv_event_t *e)
{
    uintptr_t page_index = (uintptr_t)lv_event_get_user_data(e);
    show_page((uint8_t)page_index);
}

static void control_button_event_cb(lv_event_t *e)
{
    control_item_t *item = (control_item_t *)lv_event_get_user_data(e);
    if (item == NULL) {
        return;
    }

    if (g_auto_mode) {
        return;
    }

    set_control_item_state(item, (uint8_t)((item->state + 1) % item->state_count), true);
}

static void mode_button_event_cb(lv_event_t *e)
{
    (void)e;
    example_lvgl_set_auto_mode(!g_auto_mode);
}

static void update_header_time(void)
{
    char time_text[32] = "--";
    time_t now = 0;
    struct tm timeinfo = {0};

    time(&now);
    localtime_r(&now, &timeinfo);
    if (timeinfo.tm_year >= (2024 - 1900)) {
        snprintf(time_text,
                 sizeof(time_text),
                 "%d\xE6\x9C\x88%d\xE6\x97\xA5 %02d:%02d",
                 timeinfo.tm_mon + 1,
                 timeinfo.tm_mday,
                 timeinfo.tm_hour,
                 timeinfo.tm_min);
    }

    for (uint8_t i = 0; i < PAGE_COUNT; i++) {
        if (g_header_time_label[i] != NULL) {
            lv_label_set_text(g_header_time_label[i], time_text);
        }
    }
}

static void update_header_location(void)
{
    const char *text = (g_location_text[0] != '\0') ? g_location_text : TEXT_LOCATING;

    for (uint8_t i = 0; i < PAGE_COUNT; i++) {
        if (g_header_location_label[i] != NULL) {
            lv_label_set_text(g_header_location_label[i], text);
        }
    }
}

static void update_header_weather(void)
{
    const char *text = (g_weather_text[0] != '\0') ? g_weather_text : TEXT_WEATHER_PENDING;

    for (uint8_t i = 0; i < PAGE_COUNT; i++) {
        if (g_header_weather_label[i] != NULL) {
            lv_label_set_text(g_header_weather_label[i], text);
        }
    }

    update_weather_icons();
}

static void header_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    update_header_time();
}

static void create_nav_button(lv_obj_t *parent, uint8_t target_page, const char *text)
{
    lv_obj_t *nav_btn = lv_btn_create(parent);
    lv_obj_set_size(nav_btn, 68, 40);
    lv_obj_align(nav_btn, LV_ALIGN_TOP_RIGHT, 0, -2);
    lv_obj_set_style_radius(nav_btn, 14, 0);
    lv_obj_set_style_bg_color(nav_btn, lv_color_hex(0x4E9F58), 0);
    lv_obj_set_style_border_width(nav_btn, 0, 0);
    lv_obj_add_event_cb(nav_btn, page_button_event_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)target_page);

    lv_obj_t *nav_label = lv_label_create(nav_btn);
    lv_label_set_text(nav_label, text);
    apply_cn_font(nav_label, lv_color_white());
    lv_obj_center(nav_label);
}

static void create_weather_chip(lv_obj_t *parent, uint8_t page_index)
{
    g_weather_sun_icon[page_index] = create_sun_icon(parent);
    lv_obj_align(g_weather_sun_icon[page_index], LV_ALIGN_TOP_LEFT, 110, -4);

    g_weather_cloud_icon[page_index] = create_cloud_icon(parent, false);
    lv_obj_align(g_weather_cloud_icon[page_index], LV_ALIGN_TOP_LEFT, 110, -2);

    g_weather_rain_icon[page_index] = create_cloud_icon(parent, true);
    lv_obj_align(g_weather_rain_icon[page_index], LV_ALIGN_TOP_LEFT, 110, -2);

    g_header_weather_label[page_index] = lv_label_create(parent);
    lv_label_set_text(g_header_weather_label[page_index], TEXT_WEATHER_PENDING);
    apply_cn_font(g_header_weather_label[page_index], lv_color_hex(0x2C5E47));
    lv_obj_align(g_header_weather_label[page_index], LV_ALIGN_TOP_LEFT, 110, 32);
}

static void create_page_header(lv_obj_t *parent, uint8_t page_index)
{
    lv_obj_t *header = lv_obj_create(parent);
    lv_obj_set_size(header, 220, 66);
    lv_obj_align(header, LV_ALIGN_TOP_LEFT, 10, 8);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(header, 12, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0xF6FFF4), 0);
    lv_obj_set_style_bg_grad_color(header, lv_color_hex(0xDDEFD9), 0);
    lv_obj_set_style_bg_grad_dir(header, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_bg_opa(header, LV_OPA_90, 0);
    lv_obj_set_style_border_width(header, 1, 0);
    lv_obj_set_style_border_color(header, lv_color_hex(0xB7D9BC), 0);
    lv_obj_set_style_pad_all(header, 6, 0);

    g_header_time_label[page_index] = lv_label_create(header);
    lv_label_set_text(g_header_time_label[page_index], "--");
    apply_cn_font(g_header_time_label[page_index], lv_color_hex(0x183C2D));
    lv_obj_align(g_header_time_label[page_index], LV_ALIGN_TOP_LEFT, 0, -2);

    if (page_index == PAGE_DATA) {
        create_nav_button(header, PAGE_CONTROL, TEXT_NEXT_PAGE);
    } else if (page_index == PAGE_CONTROL) {
        create_nav_button(header, PAGE_DATA, TEXT_PREV_PAGE);
    }

    create_weather_chip(header, page_index);

    g_header_location_label[page_index] = lv_label_create(header);
    lv_obj_set_width(g_header_location_label[page_index], 132);
    lv_label_set_long_mode(g_header_location_label[page_index], LV_LABEL_LONG_CLIP);
    lv_label_set_text(g_header_location_label[page_index], TEXT_LOCATING);
    apply_cn_font(g_header_location_label[page_index], lv_color_hex(0x436854));
    lv_obj_align(g_header_location_label[page_index], LV_ALIGN_BOTTOM_LEFT, 0, 0);
}

static void create_mode_button(lv_obj_t *parent, uint8_t page_index, lv_coord_t x, lv_coord_t y)
{
    g_mode_button[page_index] = lv_btn_create(parent);
    lv_obj_set_size(g_mode_button[page_index], 104, 42);
    lv_obj_align(g_mode_button[page_index], LV_ALIGN_TOP_LEFT, x, y);
    lv_obj_set_style_radius(g_mode_button[page_index], 10, 0);
    lv_obj_set_style_border_width(g_mode_button[page_index], 0, 0);
    lv_obj_add_event_cb(g_mode_button[page_index], mode_button_event_cb, LV_EVENT_CLICKED, NULL);

    g_mode_label[page_index] = lv_label_create(g_mode_button[page_index]);
    apply_cn_font(g_mode_label[page_index], lv_color_white());
    lv_obj_center(g_mode_label[page_index]);
}

static void create_data_page(lv_obj_t *parent)
{
    g_temp_value_label = create_sensor_card(parent, 10, 74, 104, 42, "\xE6\xB8\xA9\xE5\xBA\xA6\xEF\xBC\x9A--C", lv_color_hex(0xF47C48));
    g_humidity_value_label = create_sensor_card(parent, 126, 74, 104, 42, "\xE6\xB9\xBF\xE5\xBA\xA6\xEF\xBC\x9A--%", lv_color_hex(0x36A3FF));
    g_light_value_label = create_sensor_card(parent, 10, 122, 104, 42, "\xE5\x85\x89\xE7\x85\xA7\xEF\xBC\x9A--%", lv_color_hex(0xF7B801));
    g_soil_value_label = create_sensor_card(parent, 126, 122, 104, 42, "\xE5\x9C\x9F\xE5\xA3\xA4\xEF\xBC\x9A--%", lv_color_hex(0x8B5E3C));
    g_co2_value_label = create_sensor_card(parent, 10, 170, 104, 42, "\x43\x4F\xE2\x82\x82\xEF\xBC\x9A--ppm", lv_color_hex(0x6C63FF));
    create_mode_button(parent, PAGE_DATA, 126, 170);
    create_advice_box(parent, 218, TEXT_CROP_ADVICE_TITLE, &g_crop_advice_label);
}

static void create_control_page(lv_obj_t *parent)
{
    const lv_coord_t positions[4][2] = {
        {10, 78},
        {126, 78},
        {10, 126},
        {126, 126},
    };

    for (uint8_t i = 0; i < 4; i++) {
        lv_obj_t *button = lv_btn_create(parent);
        lv_obj_set_size(button, 104, 40);
        lv_obj_align(button, LV_ALIGN_TOP_LEFT, positions[i][0], positions[i][1]);
        lv_obj_set_style_radius(button, 10, 0);
        lv_obj_set_style_border_width(button, 0, 0);
        lv_obj_add_event_cb(button, control_button_event_cb, LV_EVENT_CLICKED, &g_controls[i]);

        lv_obj_t *state_label = lv_label_create(button);
        lv_label_set_text_fmt(state_label, "%s\xEF\xBC\x9A%s", g_controls[i].name, g_controls[i].state_texts[0]);
        apply_cn_font(state_label, lv_color_hex(0x456554));
        lv_obj_center(state_label);

        g_controls[i].button = button;
        g_controls[i].state_label = state_label;
    }

    lv_obj_t *lamp_btn = lv_btn_create(parent);
    lv_obj_set_size(lamp_btn, 104, 40);
    lv_obj_align(lamp_btn, LV_ALIGN_TOP_LEFT, 10, 174);
    lv_obj_set_style_radius(lamp_btn, 10, 0);
    lv_obj_set_style_border_width(lamp_btn, 0, 0);
    lv_obj_add_event_cb(lamp_btn, control_button_event_cb, LV_EVENT_CLICKED, &g_controls[4]);

    lv_obj_t *lamp_state = lv_label_create(lamp_btn);
    lv_label_set_text_fmt(lamp_state, "%s\xEF\xBC\x9A%s", g_controls[4].name, g_controls[4].state_texts[0]);
    apply_cn_font(lamp_state, lv_color_hex(0x456554));
    lv_obj_center(lamp_state);

    g_controls[4].button = lamp_btn;
    g_controls[4].state_label = lamp_state;

    create_mode_button(parent, PAGE_CONTROL, 126, 174);
    create_advice_box(parent, 218, TEXT_CONTROL_ADVICE_TITLE, &g_control_advice_label);
}

static void create_background(lv_obj_t *scr)
{
    lv_obj_set_style_bg_color(scr, lv_color_hex(0xDFF7C8), 0);
    lv_obj_set_style_bg_grad_color(scr, lv_color_hex(0x8FD8A8), 0);
    lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, 0);

    lv_obj_t *haze = lv_obj_create(scr);
    lv_obj_set_size(haze, 260, 92);
    lv_obj_align(haze, LV_ALIGN_TOP_MID, 0, -8);
    lv_obj_clear_flag(haze, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(haze, 30, 0);
    lv_obj_set_style_bg_color(haze, lv_color_hex(0xF8FFF6), 0);
    lv_obj_set_style_bg_opa(haze, LV_OPA_50, 0);
    lv_obj_set_style_border_width(haze, 0, 0);

    lv_obj_t *sun = lv_obj_create(scr);
    lv_obj_set_size(sun, 44, 44);
    lv_obj_align(sun, LV_ALIGN_TOP_RIGHT, -14, 12);
    lv_obj_clear_flag(sun, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(sun, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(sun, lv_color_hex(0xFFE58A), 0);
    lv_obj_set_style_bg_opa(sun, LV_OPA_70, 0);
    lv_obj_set_style_border_width(sun, 0, 0);
}

void example_lvgl_set_dht11(int temperature_c, int humidity_percent, bool valid)
{
    if (valid) {
        g_temperature_c = temperature_c;
        g_humidity_percent = humidity_percent;
        g_temp_valid = true;
        g_humidity_valid = true;
        if (g_temp_value_label != NULL) {
            lv_label_set_text_fmt(g_temp_value_label,
                                  "%s\xEF\xBC\x9A%dC",
                                  TEXT_TEMP_LABEL,
                                  temperature_c);
        }
        if (g_humidity_value_label != NULL) {
            lv_label_set_text_fmt(g_humidity_value_label,
                                  "%s\xEF\xBC\x9A%d%%",
                                  TEXT_HUMIDITY_LABEL,
                                  humidity_percent);
        }
    } else {
        g_temp_valid = false;
        g_humidity_valid = false;
    }

    update_crop_advice();
}

void example_lvgl_set_light(int intensity_percent, bool valid)
{
    if (valid) {
        g_light_percent = intensity_percent;
        g_light_valid = true;
        if (g_light_value_label != NULL) {
            lv_label_set_text_fmt(g_light_value_label,
                                  "%s\xEF\xBC\x9A%d%%",
                                  TEXT_LIGHT_LABEL,
                                  intensity_percent);
        }
    } else {
        g_light_valid = false;
    }

    update_crop_advice();
}

void example_lvgl_set_soil_moisture(int moisture_percent, bool valid)
{
    if (valid) {
        g_soil_percent = moisture_percent;
        g_soil_valid = true;
        if (g_soil_value_label != NULL) {
            lv_label_set_text_fmt(g_soil_value_label,
                                  "%s\xEF\xBC\x9A%d%%",
                                  TEXT_SOIL_LABEL,
                                  moisture_percent);
        }
    } else {
        g_soil_valid = false;
    }

    update_crop_advice();
}

void example_lvgl_set_co2(uint16_t co2_ppm, bool valid)
{
    if (valid) {
        g_co2_ppm = co2_ppm;
        g_co2_valid = true;
        if (g_co2_value_label != NULL) {
            lv_label_set_text_fmt(g_co2_value_label,
                                  "%s\xEF\xBC\x9A%uppm",
                                  TEXT_CO2_LABEL,
                                  (unsigned int)co2_ppm);
        }
    } else {
        g_co2_valid = false;
    }

    update_crop_advice();
}

void example_lvgl_set_location(const char *location, const char *detail, bool valid)
{
    (void)detail;
    (void)valid;

    if (location != NULL && location[0] != '\0') {
        strlcpy(g_location_text, location, sizeof(g_location_text));
    } else {
        strlcpy(g_location_text, TEXT_LOCATING, sizeof(g_location_text));
    }

    update_header_location();
}

void example_lvgl_set_weather(const char *weather)
{
    if (weather != NULL && weather[0] != '\0') {
        strlcpy(g_weather_text, weather, sizeof(g_weather_text));
    } else {
        strlcpy(g_weather_text, TEXT_WEATHER_PENDING, sizeof(g_weather_text));
    }

    if (strstr(g_weather_text, "\xE9\x9B\xA8") != NULL) {
        g_weather_state = WEATHER_RAINY;
    } else if (strstr(g_weather_text, "\xE4\xBA\x91") != NULL) {
        g_weather_state = WEATHER_CLOUDY;
    } else if (strstr(g_weather_text, "\xE6\x99\xB4") != NULL) {
        g_weather_state = WEATHER_SUNNY;
    } else {
        g_weather_state = WEATHER_NEUTRAL;
    }

    update_header_weather();
}

void example_lvgl_set_crop_advice(const char *text)
{
    if (g_crop_advice_label != NULL && text != NULL && text[0] != '\0') {
        g_ai_crop_advice_active = true;
        lv_label_set_text(g_crop_advice_label, text);
    }
}

void example_lvgl_set_control_advice(const char *text)
{
    if (g_control_advice_label != NULL && text != NULL && text[0] != '\0') {
        g_ai_control_advice_active = true;
        lv_label_set_text(g_control_advice_label, text);
    }
}

void example_lvgl_demo_ui(lv_disp_t *disp)
{
    (void)disp;

    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    create_background(scr);

    strlcpy(g_location_text, TEXT_LOCATING, sizeof(g_location_text));
    strlcpy(g_weather_text, TEXT_WEATHER_PENDING, sizeof(g_weather_text));
    g_weather_state = WEATHER_NEUTRAL;

    for (uint8_t i = 0; i < PAGE_COUNT; i++) {
        g_pages[i] = lv_obj_create(scr);
        lv_obj_set_size(g_pages[i], 240, 320);
        lv_obj_align(g_pages[i], LV_ALIGN_TOP_LEFT, 0, 0);
        lv_obj_clear_flag(g_pages[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(g_pages[i], lv_color_hex(0xF8FFF4), 0);
        lv_obj_set_style_bg_opa(g_pages[i], LV_OPA_20, 0);
        lv_obj_set_style_border_width(g_pages[i], 0, 0);
        lv_obj_set_style_pad_all(g_pages[i], 0, 0);
        create_page_header(g_pages[i], i);
    }

    create_data_page(g_pages[PAGE_DATA]);
    create_control_page(g_pages[PAGE_CONTROL]);
    show_page(PAGE_DATA);

    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        refresh_control_button(&g_controls[i]);
    }

    refresh_mode_buttons();
    refresh_control_interactivity();
    update_header_time();
    update_header_location();
    update_header_weather();
    update_crop_advice();
    update_control_advice();
    lv_timer_create(header_timer_cb, 1000, NULL);
}

