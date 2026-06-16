#include "crop_ai_service.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "esp_crt_bundle.h"
#include "esp_err.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

static const char *TAG = "crop_ai_service";
static const char *ARK_CHAT_URL = "https://ark.cn-beijing.volces.com/api/v3/chat/completions";
#define CROP_AI_HTTP_TIMEOUT_MS 45000
#define CROP_AI_HTTP_RETRY_COUNT 2
#define CROP_AI_RESPONSE_BUFFER_SIZE 16384

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
} http_response_ctx_t;

static esp_err_t crop_ai_http_event_handler(esp_http_client_event_t *evt)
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

static bool crop_ai_text_is_on(const char *text)
{
    return text != NULL && (strcmp(text, "on") == 0 || strcmp(text, "ON") == 0);
}

static const char *crop_ai_value_or_na(bool valid, char *buffer, size_t buffer_size, int value, const char *suffix)
{
    if (!valid) {
        strlcpy(buffer, "NA", buffer_size);
        return buffer;
    }

    snprintf(buffer, buffer_size, "%d%s", value, suffix);
    return buffer;
}

static cJSON *crop_ai_extract_json_object(const char *content)
{
    const char *start = NULL;
    const char *end = NULL;
    size_t len = 0;
    char json_text[768] = {0};

    if (content == NULL) {
        return NULL;
    }

    start = strchr(content, '{');
    end = strrchr(content, '}');
    if (start == NULL || end == NULL || end <= start) {
        return NULL;
    }

    len = (size_t)(end - start + 1);
    if (len >= sizeof(json_text)) {
        len = sizeof(json_text) - 1;
    }

    memcpy(json_text, start, len);
    json_text[len] = '\0';
    return cJSON_Parse(json_text);
}

esp_err_t crop_ai_service_analyze(const crop_ai_input_t *input, crop_ai_result_t *result)
{
    char auth_header[192] = {0};
    char temp_text[24] = {0};
    char humidity_text[24] = {0};
    char co2_text[24] = {0};
    char light_text[24] = {0};
    char soil_text[24] = {0};
    char *user_prompt = NULL;
    char *payload = NULL;
    char *response = NULL;
    http_response_ctx_t response_ctx = {
        .buffer = NULL,
        .capacity = 0,
        .length = 0,
    };
    esp_http_client_config_t config = {0};
    esp_http_client_handle_t client = NULL;
    esp_err_t ret = ESP_OK;
    int status_code = 0;
    cJSON *root = NULL;
    cJSON *messages = NULL;
    cJSON *system_msg = NULL;
    cJSON *user_msg = NULL;
    cJSON *choices = NULL;
    cJSON *choice0 = NULL;
    cJSON *message = NULL;
    cJSON *content = NULL;
    cJSON *result_json = NULL;
    cJSON *summary = NULL;
    cJSON *status = NULL;
    cJSON *control_advice = NULL;
    cJSON *risk = NULL;
    cJSON *pump = NULL;
    cJSON *fan = NULL;
    cJSON *pest_lamp = NULL;
    char *payload_text = NULL;
    int attempt = 0;

    if (input == NULL || result == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (CONFIG_EXAMPLE_ARK_API_KEY[0] == '\0' || CONFIG_EXAMPLE_ARK_ENDPOINT_ID[0] == '\0') {
        return ESP_ERR_INVALID_STATE;
    }

    memset(result, 0, sizeof(*result));
    user_prompt = calloc(1, 768);
    payload = calloc(1, 1792);
    response = calloc(1, CROP_AI_RESPONSE_BUFFER_SIZE);
    if (user_prompt == NULL || payload == NULL || response == NULL) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }
    response_ctx.buffer = response;
    response_ctx.capacity = CROP_AI_RESPONSE_BUFFER_SIZE;

    crop_ai_value_or_na(input->has_temperature, temp_text, sizeof(temp_text), input->temperature_c, "C");
    crop_ai_value_or_na(input->has_humidity, humidity_text, sizeof(humidity_text), input->humidity_percent, "%");
    crop_ai_value_or_na(input->has_co2, co2_text, sizeof(co2_text), input->co2_ppm, "ppm");
    crop_ai_value_or_na(input->has_light, light_text, sizeof(light_text), input->light_percent, "%");
    crop_ai_value_or_na(input->has_soil_moisture, soil_text, sizeof(soil_text), input->soil_moisture_percent, "%");

    snprintf(user_prompt,
             768,
             "Crop:%s; Location:%s; Weather:%s; Temp:%s; Humidity:%s; CO2:%s; Light:%s; Soil:%s. ",
             (input->crop_name != NULL && input->crop_name[0] != '\0') ? input->crop_name : "general crop",
             (input->location != NULL && input->location[0] != '\0') ? input->location : "unknown area",
             (input->weather != NULL && input->weather[0] != '\0') ? input->weather : "unknown weather",
             temp_text,
             humidity_text,
             co2_text,
             light_text,
             soil_text);
    strlcat(user_prompt, "Return only one JSON object. ", 768);
    strlcat(user_prompt, "Schema:", 768);
    strlcat(user_prompt,
            "{\"summary\":\"\",\"status\":\"\",\"control_advice\":\"\",\"pump\":\"on/off\",\"fan\":\"on/off\",\"pest_lamp\":\"on/off\",\"risk\":\"low/medium/high\"}. ",
            768);
    strlcat(user_prompt, "Use concise Simplified Chinese. ", 768);
    strlcat(user_prompt, "summary<=12 Chinese chars. ", 768);
    strlcat(user_prompt, "status should explain if temp humidity light CO2 and soil fit tomato growth. ", 768);
    strlcat(user_prompt, "control_advice should explain pump fan and pest lamp actions within 48 Chinese chars. Use Chinese term 诱虫灯, never say 补光灯.", 768);

    root = cJSON_CreateObject();
    messages = cJSON_CreateArray();
    system_msg = cJSON_CreateObject();
    user_msg = cJSON_CreateObject();
    if (root == NULL || messages == NULL || system_msg == NULL || user_msg == NULL) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }

    cJSON_AddStringToObject(system_msg, "role", "system");
    cJSON_AddStringToObject(system_msg,
                            "content",
                            "You are an agricultural environment assistant. "
                            "Analyze the sensor data and return only the requested JSON object.");
    cJSON_AddStringToObject(user_msg, "role", "user");
    cJSON_AddStringToObject(user_msg, "content", user_prompt);
    cJSON_AddItemToArray(messages, system_msg);
    cJSON_AddItemToArray(messages, user_msg);
    system_msg = NULL;
    user_msg = NULL;

    cJSON_AddStringToObject(root, "model", CONFIG_EXAMPLE_ARK_ENDPOINT_ID);
    cJSON_AddNumberToObject(root, "temperature", 0.2);
    cJSON_AddNumberToObject(root, "max_tokens", 256);
    cJSON *thinking = cJSON_CreateObject();
    if (thinking == NULL) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }
    cJSON_AddStringToObject(thinking, "type", "disabled");
    cJSON_AddItemToObject(root, "thinking", thinking);
    cJSON_AddItemToObject(root, "messages", messages);
    messages = NULL;

    payload_text = cJSON_PrintUnformatted(root);
    if (payload_text == NULL) {
        ret = ESP_ERR_NO_MEM;
        goto cleanup;
    }
    strlcpy(payload, payload_text, 1792);
    cJSON_free(payload_text);
    payload_text = NULL;
    ESP_LOGI(TAG, "Doubao request start: endpoint=%s", CONFIG_EXAMPLE_ARK_ENDPOINT_ID);

    config.url = ARK_CHAT_URL;
    config.method = HTTP_METHOD_POST;
    config.timeout_ms = CROP_AI_HTTP_TIMEOUT_MS;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.event_handler = crop_ai_http_event_handler;
    config.user_data = &response_ctx;
    snprintf(auth_header, sizeof(auth_header), "Bearer %s", CONFIG_EXAMPLE_ARK_API_KEY);

    for (attempt = 1; attempt <= CROP_AI_HTTP_RETRY_COUNT; attempt++) {
        response_ctx.length = 0;
        response[0] = '\0';

        client = esp_http_client_init(&config);
        if (client == NULL) {
            ret = ESP_ERR_NO_MEM;
            goto cleanup;
        }

        esp_http_client_set_header(client, "Content-Type", "application/json");
        esp_http_client_set_header(client, "Authorization", auth_header);
        esp_http_client_set_post_field(client, payload, strlen(payload));

        ret = esp_http_client_perform(client);
        if (ret == ESP_OK) {
            status_code = esp_http_client_get_status_code(client);
            if (status_code == 200) {
                break;
            }
            ESP_LOGW(TAG, "HTTP status code=%d response=%s", status_code, response);
            ret = ESP_FAIL;
        } else {
            ESP_LOGW(TAG, "HTTP request failed on attempt %d/%d: %s",
                     attempt,
                     CROP_AI_HTTP_RETRY_COUNT,
                     esp_err_to_name(ret));
        }

        esp_http_client_cleanup(client);
        client = NULL;
        if (attempt < CROP_AI_HTTP_RETRY_COUNT) {
            vTaskDelay(pdMS_TO_TICKS(1500));
        }
    }

    if (ret != ESP_OK || status_code != 200) {
        goto cleanup;
    }
    ESP_LOGI(TAG, "Doubao raw response len=%u", (unsigned int)strlen(response));
    ESP_LOGI(TAG, "Doubao raw response: %s", response);

    cJSON_Delete(root);
    root = cJSON_Parse(response);
    if (root == NULL) {
        ESP_LOGW(TAG, "parse Ark response failed");
        ret = ESP_ERR_INVALID_RESPONSE;
        goto cleanup;
    }

    choices = cJSON_GetObjectItem(root, "choices");
    choice0 = cJSON_IsArray(choices) ? cJSON_GetArrayItem(choices, 0) : NULL;
    message = cJSON_GetObjectItem(choice0, "message");
    content = cJSON_GetObjectItem(message, "content");
    if (!cJSON_IsString(content)) {
        ret = ESP_ERR_INVALID_RESPONSE;
        goto cleanup;
    }

    result_json = crop_ai_extract_json_object(content->valuestring);
    if (result_json == NULL) {
        ESP_LOGW(TAG, "model content is not valid json: %s", content->valuestring);
        ret = ESP_ERR_INVALID_RESPONSE;
        goto cleanup;
    }

    summary = cJSON_GetObjectItem(result_json, "summary");
    status = cJSON_GetObjectItem(result_json, "status");
    control_advice = cJSON_GetObjectItem(result_json, "control_advice");
    risk = cJSON_GetObjectItem(result_json, "risk");
    pump = cJSON_GetObjectItem(result_json, "pump");
    fan = cJSON_GetObjectItem(result_json, "fan");
    pest_lamp = cJSON_GetObjectItem(result_json, "pest_lamp");
    if (!cJSON_IsString(summary) || !cJSON_IsString(status) || !cJSON_IsString(control_advice)) {
        ret = ESP_ERR_INVALID_RESPONSE;
        goto cleanup;
    }

    result->valid = true;
    result->suggest_pump_on = cJSON_IsString(pump) && crop_ai_text_is_on(pump->valuestring);
    result->suggest_fan_on = cJSON_IsString(fan) && crop_ai_text_is_on(fan->valuestring);
    result->suggest_pest_lamp_on = cJSON_IsString(pest_lamp) && crop_ai_text_is_on(pest_lamp->valuestring);
    strlcpy(result->summary, summary->valuestring, sizeof(result->summary));
    strlcpy(result->status, status->valuestring, sizeof(result->status));
    strlcpy(result->control_advice, control_advice->valuestring, sizeof(result->control_advice));
    strlcpy(result->risk, cJSON_IsString(risk) ? risk->valuestring : "medium", sizeof(result->risk));
    ESP_LOGI(TAG, "Doubao parsed result ok");
    ESP_LOGI(TAG, "AI status: %s | %s", result->summary, result->status);
    ESP_LOGI(TAG, "AI control: %s", result->control_advice);

cleanup:
    if (client != NULL) {
        esp_http_client_cleanup(client);
    }
    if (payload_text != NULL) {
        cJSON_free(payload_text);
    }
    free(user_prompt);
    free(payload);
    free(response);
    cJSON_Delete(result_json);
    cJSON_Delete(root);
    cJSON_Delete(messages);
    cJSON_Delete(system_msg);
    cJSON_Delete(user_msg);
    return ret;
}
