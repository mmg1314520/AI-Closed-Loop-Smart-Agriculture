#include "weather_service.h"

#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "esp_check.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"

static const char *TAG = "weather_service";

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
} http_response_ctx_t;

static esp_err_t weather_http_event_handler(esp_http_client_event_t *evt)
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

static const char *weather_code_to_text(int code)
{
    switch (code) {
    case 0:
    case 1:
        return "\xE6\x99\xB4";
    case 2:
    case 3:
    case 45:
    case 48:
        return "\xE5\xA4\x9A\xE4\xBA\x91";
    case 51:
    case 53:
    case 55:
    case 56:
    case 57:
    case 61:
    case 63:
    case 65:
    case 66:
    case 67:
    case 80:
    case 81:
    case 82:
        return "\xE5\xB0\x8F\xE9\x9B\xA8";
    case 71:
    case 73:
    case 75:
    case 77:
    case 85:
    case 86:
        return "\xE9\x98\xB4";
    case 95:
    case 96:
    case 99:
        return "\xE9\x9B\xB7\xE9\x9B\xA8";
    default:
        return "\xE5\xA4\xA9\xE6\xB0\x94\xE4\xB8\xAD";
    }
}

esp_err_t weather_service_fetch(double latitude,
                                double longitude,
                                char *weather_text,
                                size_t weather_text_size)
{
    char url[320] = {0};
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
    cJSON *root = NULL;
    cJSON *current = NULL;
    cJSON *weather_code = NULL;

    ESP_RETURN_ON_FALSE(weather_text != NULL, ESP_ERR_INVALID_ARG, TAG, "weather_text is null");
    ESP_RETURN_ON_FALSE(weather_text_size > 0, ESP_ERR_INVALID_ARG, TAG, "weather_text_size is zero");

    snprintf(url,
             sizeof(url),
             "https://api.open-meteo.com/v1/forecast?latitude=%.6f&longitude=%.6f&current=weather_code&timezone=auto",
             latitude,
             longitude);

    config.url = url;
    config.method = HTTP_METHOD_GET;
    config.timeout_ms = 10000;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.event_handler = weather_http_event_handler;
    config.user_data = &response_ctx;

    client = esp_http_client_init(&config);
    ESP_RETURN_ON_FALSE(client != NULL, ESP_ERR_NO_MEM, TAG, "http client init failed");

    ret = esp_http_client_perform(client);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "HTTP request failed: %s", esp_err_to_name(ret));
        esp_http_client_cleanup(client);
        return ret;
    }

    status_code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    if (status_code != 200) {
        ESP_LOGW(TAG, "HTTP status code=%d", status_code);
        return ESP_FAIL;
    }

    root = cJSON_Parse(response);
    ESP_RETURN_ON_FALSE(root != NULL, ESP_ERR_INVALID_RESPONSE, TAG, "parse json failed");

    current = cJSON_GetObjectItem(root, "current");
    weather_code = cJSON_GetObjectItem(current, "weather_code");
    if (!cJSON_IsNumber(weather_code)) {
        cJSON_Delete(root);
        return ESP_ERR_INVALID_RESPONSE;
    }

    strlcpy(weather_text, weather_code_to_text(weather_code->valueint), weather_text_size);
    ESP_LOGI(TAG, "Weather fetched: code=%d text=%s", weather_code->valueint, weather_text);

    cJSON_Delete(root);
    return ESP_OK;
}
