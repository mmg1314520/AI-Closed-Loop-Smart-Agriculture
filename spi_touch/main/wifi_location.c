#include "wifi_location.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cJSON.h"
#include "esp_check.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_sntp.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

static const char *TAG = "wifi_location";
static const int WIFI_CONNECTED_BIT = BIT0;
static const char *TEXT_DATE_SYNCING = "\xE6\x97\xA5\xE6\x9C\x9F\xE5\x90\x8C\xE6\xAD\xA5\xE4\xB8\xAD";
static const char *TEXT_CITY_CHONGQING = "\xE9\x87\x8D\xE5\xBA\x86\xE5\xB8\x82";
static const char *TEXT_DISTRICT_BANAN = "\xE5\xB7\xB4\xE5\x8D\x97\xE5\x8C\xBA";

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
} http_response_ctx_t;

static EventGroupHandle_t s_wifi_event_group = NULL;
static bool s_initialized = false;
static bool s_time_sync_started = false;
static esp_event_handler_instance_t s_wifi_event_instance = NULL;
static esp_event_handler_instance_t s_ip_event_instance = NULL;
static char s_last_error_text[64] = "BOOT";

static void wifi_location_set_last_error_text(const char *text)
{
    if (text == NULL || text[0] == '\0') {
        strlcpy(s_last_error_text, "UNKNOWN", sizeof(s_last_error_text));
        return;
    }

    strlcpy(s_last_error_text, text, sizeof(s_last_error_text));
}

void wifi_location_get_date_text(char *buffer, size_t buffer_size)
{
    time_t now = 0;
    struct tm timeinfo = {0};

    if (buffer == NULL || buffer_size == 0) {
        return;
    }

    time(&now);
    localtime_r(&now, &timeinfo);
    if (timeinfo.tm_year >= (2024 - 1900)) {
        snprintf(buffer,
                 buffer_size,
                 "%04d\xE5\xB9\xB4%02d\xE6\x9C\x88%02d\xE6\x97\xA5",
                 timeinfo.tm_year + 1900,
                 timeinfo.tm_mon + 1,
                 timeinfo.tm_mday);
    } else {
        strlcpy(buffer, TEXT_DATE_SYNCING, buffer_size);
    }
}

static void wifi_location_start_time_sync(void)
{
    if (s_time_sync_started) {
        return;
    }

    setenv("TZ", "CST-8", 1);
    tzset();

    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "ntp.aliyun.com");
    esp_sntp_setservername(1, "ntp1.aliyun.com");
    esp_sntp_init();

    s_time_sync_started = true;
    ESP_LOGI(TAG, "SNTP started");
}

static void wifi_location_compose_text(const char *province,
                                       const char *city,
                                       const char *district,
                                       const char *address,
                                       wifi_location_info_t *info)
{
    const char *city_text = (city != NULL) ? city : "";
    const char *district_text = (district != NULL) ? district : "";
    const char *province_text = (province != NULL) ? province : "";
    const char *address_text = (address != NULL) ? address : "";

    if (city_text[0] != '\0' && district_text[0] != '\0') {
        snprintf(info->location, sizeof(info->location), "%s%s", city_text, district_text);
    } else if (city_text[0] != '\0') {
        if (strcmp(city_text, TEXT_CITY_CHONGQING) == 0) {
            snprintf(info->location, sizeof(info->location), "%s%s", city_text, TEXT_DISTRICT_BANAN);
        } else {
            snprintf(info->location, sizeof(info->location), "%s", city_text);
        }
    } else if (province_text[0] != '\0') {
        snprintf(info->location, sizeof(info->location), "%s", province_text);
    } else {
        snprintf(info->location, sizeof(info->location), "NET OK");
    }

    wifi_location_get_date_text(info->detail, sizeof(info->detail));

    if (province_text[0] != '\0' || city_text[0] != '\0' || district_text[0] != '\0') {
        wifi_location_set_last_error_text("OK");
        ESP_LOGI(TAG,
                 "Baidu parsed location: province=%s city=%s district=%s address=%s",
                 province_text,
                 city_text,
                 district_text,
                 address_text);
    } else {
        wifi_location_set_last_error_text("NO_REGION");
        ESP_LOGW(TAG, "Baidu returned no province/city/district, likely coarse IP mapping only");
    }
}

static esp_err_t wifi_location_http_event_handler(esp_http_client_event_t *evt)
{
    http_response_ctx_t *ctx = (http_response_ctx_t *)evt->user_data;

    if (evt->event_id != HTTP_EVENT_ON_DATA || ctx == NULL || ctx->buffer == NULL || evt->data == NULL) {
        return ESP_OK;
    }

    if (evt->data_len <= 0 || ctx->length >= ctx->capacity - 1) {
        return ESP_OK;
    }

    size_t copy_len = (size_t)evt->data_len;
    size_t remain = (ctx->capacity - 1) - ctx->length;
    if (copy_len > remain) {
        copy_len = remain;
    }

    memcpy(ctx->buffer + ctx->length, evt->data, copy_len);
    ctx->length += copy_len;
    ctx->buffer[ctx->length] = '\0';
    return ESP_OK;
}

static void wifi_location_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        ESP_LOGW(TAG, "WiFi disconnected, reconnecting...");
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "WiFi connected, IP=" IPSTR, IP2STR(&event->ip_info.ip));
        wifi_location_set_last_error_text("WIFI_OK");
        wifi_location_start_time_sync();
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

static esp_err_t wifi_location_parse_response(const char *json, wifi_location_info_t *info)
{
    cJSON *root = NULL;
    cJSON *content = NULL;
    cJSON *address_detail = NULL;
    cJSON *point = NULL;
    cJSON *status = NULL;
    cJSON *address = NULL;
    cJSON *province = NULL;
    cJSON *city = NULL;
    cJSON *district = NULL;
    cJSON *x = NULL;
    cJSON *y = NULL;
    int status_code = -1;

    ESP_RETURN_ON_FALSE(json != NULL, ESP_ERR_INVALID_ARG, TAG, "json is null");
    ESP_RETURN_ON_FALSE(info != NULL, ESP_ERR_INVALID_ARG, TAG, "info is null");

    root = cJSON_Parse(json);
    if (root == NULL) {
        wifi_location_set_last_error_text("JSON_PARSE");
        ESP_LOGW(TAG, "parse json failed");
        return ESP_ERR_INVALID_RESPONSE;
    }

    status = cJSON_GetObjectItem(root, "status");
    if (!cJSON_IsNumber(status)) {
        wifi_location_set_last_error_text("JSON_STATUS");
        cJSON_Delete(root);
        return ESP_ERR_INVALID_RESPONSE;
    }

    status_code = status->valueint;
    if (status_code != 0) {
        cJSON *message = cJSON_GetObjectItem(root, "message");
        snprintf(s_last_error_text, sizeof(s_last_error_text), "BD_%d", status_code);
        ESP_LOGW(TAG, "Baidu IP location failed: status=%d message=%s",
                 status_code,
                 cJSON_IsString(message) ? message->valuestring : "<none>");
        cJSON_Delete(root);
        return ESP_FAIL;
    }

    content = cJSON_GetObjectItem(root, "content");
    address_detail = cJSON_GetObjectItem(content, "address_detail");
    address = cJSON_GetObjectItem(content, "address");
    point = cJSON_GetObjectItem(content, "point");
    province = cJSON_GetObjectItem(address_detail, "province");
    city = cJSON_GetObjectItem(address_detail, "city");
    district = cJSON_GetObjectItem(address_detail, "district");
    x = cJSON_GetObjectItem(point, "x");
    y = cJSON_GetObjectItem(point, "y");

    memset(info, 0, sizeof(*info));
    info->valid = true;
    if (cJSON_IsString(x) && cJSON_IsString(y)) {
        info->longitude = strtod(x->valuestring, NULL);
        info->latitude = strtod(y->valuestring, NULL);
        info->has_coordinates = true;
    }
    wifi_location_compose_text(cJSON_IsString(province) ? province->valuestring : "",
                               cJSON_IsString(city) ? city->valuestring : "",
                               cJSON_IsString(district) ? district->valuestring : "",
                               cJSON_IsString(address) ? address->valuestring : "",
                               info);
    cJSON_Delete(root);
    return ESP_OK;
}

esp_err_t wifi_location_init(void)
{
    esp_err_t ret = ESP_OK;
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    wifi_config_t wifi_config = {0};

    if (s_initialized) {
        return ESP_OK;
    }

    if (CONFIG_EXAMPLE_WIFI_SSID[0] == '\0') {
        wifi_location_set_last_error_text("NO_SSID");
        return ESP_ERR_INVALID_STATE;
    }

    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(ret, TAG, "nvs init failed");

    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "esp_netif init failed");
    ret = esp_event_loop_create_default();
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_RETURN_ON_ERROR(ret, TAG, "event loop init failed");
    }

    s_wifi_event_group = xEventGroupCreate();
    ESP_RETURN_ON_FALSE(s_wifi_event_group != NULL, ESP_ERR_NO_MEM, TAG, "create wifi event group failed");

    esp_netif_create_default_wifi_sta();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&cfg), TAG, "wifi init failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(WIFI_EVENT,
                                                            ESP_EVENT_ANY_ID,
                                                            &wifi_location_event_handler,
                                                            NULL,
                                                            &s_wifi_event_instance),
                        TAG, "wifi event register failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(IP_EVENT,
                                                            IP_EVENT_STA_GOT_IP,
                                                            &wifi_location_event_handler,
                                                            NULL,
                                                            &s_ip_event_instance),
                        TAG, "ip event register failed");

    strlcpy((char *)wifi_config.sta.ssid, CONFIG_EXAMPLE_WIFI_SSID, sizeof(wifi_config.sta.ssid));
    strlcpy((char *)wifi_config.sta.password, CONFIG_EXAMPLE_WIFI_PASSWORD, sizeof(wifi_config.sta.password));
    wifi_config.sta.threshold.authmode = (CONFIG_EXAMPLE_WIFI_PASSWORD[0] != '\0') ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    wifi_config.sta.pmf_cfg.capable = true;
    wifi_config.sta.pmf_cfg.required = false;

    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "set wifi mode failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &wifi_config), TAG, "set wifi config failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "wifi start failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), TAG, "disable wifi ps failed");

    s_initialized = true;
    wifi_location_set_last_error_text("WIFI_START");
    ESP_LOGI(TAG, "WiFi init complete, connecting to SSID=%s", CONFIG_EXAMPLE_WIFI_SSID);
    return ESP_OK;
}

esp_err_t wifi_location_wait_connected(int timeout_ms)
{
    EventBits_t bits = 0;

    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE, TAG, "wifi not initialized");

    bits = xEventGroupWaitBits(s_wifi_event_group,
                               WIFI_CONNECTED_BIT,
                               pdFALSE,
                               pdFALSE,
                               pdMS_TO_TICKS(timeout_ms));
    if ((bits & WIFI_CONNECTED_BIT) != 0) {
        return ESP_OK;
    }

    wifi_location_set_last_error_text("WIFI_TIMEOUT");
    return ESP_ERR_TIMEOUT;
}

esp_err_t wifi_location_fetch(wifi_location_info_t *info)
{
    char url[256] = {0};
    char response[1024] = {0};
    http_response_ctx_t response_ctx = {
        .buffer = response,
        .capacity = sizeof(response),
        .length = 0,
    };
    esp_http_client_config_t config = {0};
    esp_http_client_handle_t client = NULL;
    esp_err_t ret = ESP_OK;
    int status_code = 0;

    ESP_RETURN_ON_FALSE(info != NULL, ESP_ERR_INVALID_ARG, TAG, "info is null");
    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE, TAG, "wifi not initialized");
    if (CONFIG_EXAMPLE_BAIDU_LOCATION_AK[0] == '\0') {
        wifi_location_set_last_error_text("NO_AK");
        ESP_LOGW(TAG, "Baidu location AK not configured");
        return ESP_ERR_INVALID_STATE;
    }

    snprintf(url, sizeof(url),
             "https://api.map.baidu.com/location/ip?ak=%s&coor=bd09ll",
             CONFIG_EXAMPLE_BAIDU_LOCATION_AK);

    config.url = url;
    config.method = HTTP_METHOD_GET;
    config.timeout_ms = 10000;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.event_handler = wifi_location_http_event_handler;
    config.user_data = &response_ctx;

    client = esp_http_client_init(&config);
    if (client == NULL) {
        wifi_location_set_last_error_text("HTTP_INIT");
        ESP_LOGW(TAG, "http client init failed");
        return ESP_ERR_NO_MEM;
    }

    ret = esp_http_client_perform(client);
    if (ret != ESP_OK) {
        snprintf(s_last_error_text, sizeof(s_last_error_text), "HTTP_%X", (unsigned int)ret);
        ESP_LOGW(TAG, "HTTP request failed: %s", esp_err_to_name(ret));
        esp_http_client_cleanup(client);
        return ret;
    }

    status_code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    if (status_code != 200) {
        snprintf(s_last_error_text, sizeof(s_last_error_text), "HTTP_%d", status_code);
        ESP_LOGW(TAG, "HTTP status code=%d", status_code);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Baidu IP location response: %s", response);
    return wifi_location_parse_response(response, info);
}

const char *wifi_location_get_last_error_text(void)
{
    return s_last_error_text;
}
