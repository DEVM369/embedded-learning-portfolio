#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "board_audio.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs_flash.h"

enum { ONLINE = 1, MAX_FRAMES = 125, END_SILENCE = 20 };
static const char *TAG = "voice";
static EventGroupHandle_t network;

static void link_event(void *arg, esp_event_base_t base, int32_t id, void *event)
{
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(network, ONLINE);
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(network, ONLINE);
        esp_wifi_connect();
    }
}

static void connect_wifi(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (!esp_netif_create_default_wifi_sta() || !(network = xEventGroupCreate())) {
        abort();
    }
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED,
                                               link_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                               link_event, NULL));
    wifi_config_t wifi = {0};
    memcpy(wifi.sta.ssid, CONFIG_VOICE_SSID, strlen(CONFIG_VOICE_SSID));
    memcpy(wifi.sta.password, CONFIG_VOICE_PASSWORD, strlen(CONFIG_VOICE_PASSWORD));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());
}

static int mean_level(const int16_t *samples)
{
    int sum = 0;
    for (int i = 0; i < FRAME_SAMPLES; ++i) {
        sum += abs((int)samples[i]);
    }
    return sum / FRAME_SAMPLES;
}

/* Return bytes. Keep the first loud frame and stop after 400 ms of quiet. */
static size_t capture(esp_codec_dev_handle_t codec, int16_t *audio)
{
    int quiet = 0;
    int frames = 0;
    while (frames < MAX_FRAMES && quiet < END_SILENCE) {
        int16_t *frame = audio + frames * FRAME_SAMPLES;
        if (esp_codec_dev_read(codec, frame, FRAME_SAMPLES * sizeof(*frame)) != ESP_CODEC_DEV_OK) {
            return 0;
        }
        bool active = mean_level(frame) >= CONFIG_VOICE_THRESHOLD;
        if (frames == 0 && !active) {
            continue;
        }
        if (frames == 0) {
            ESP_LOGI(TAG, "Listening");
        }
        quiet = active ? 0 : quiet + 1;
        ++frames;
    }
    return (size_t)frames * FRAME_SAMPLES * sizeof(*audio);
}

/* The service returns a fixed byte count. Preserve an odd trailing byte between reads. */
static bool play_response(esp_http_client_handle_t http, esp_codec_dev_handle_t codec)
{
    int64_t left = esp_http_client_fetch_headers(http);
    if (esp_http_client_get_status_code(http) != 200 || left <= 0 ||
        left > 160000 || left % 2 != 0) {
        return false;
    }
    int16_t aligned[FRAME_SAMPLES];
    char *block = (char *)aligned;
    int tail = 0;
    while (left > 0) {
        int room = (int)sizeof(aligned) - tail;
        int n = esp_http_client_read(http, block + tail, left < room ? (int)left : room);
        if (n <= 0) {
            return false;
        }
        left -= n;
        int total = n + tail;
        int playable = total & ~1;
        if (playable && esp_codec_dev_write(codec, block, playable) != ESP_CODEC_DEV_OK) {
            return false;
        }
        tail = total - playable;
        if (tail) {
            block[0] = block[playable];
        }
    }
    return tail == 0;
}

static bool exchange(esp_codec_dev_handle_t codec, const int16_t *audio, size_t bytes)
{
    esp_http_client_config_t config = {.url = CONFIG_VOICE_ENDPOINT, .timeout_ms = 90000};
    esp_http_client_handle_t http = esp_http_client_init(&config);
    if (!http) {
        return false;
    }
    bool ok = false;
    esp_http_client_set_method(http, HTTP_METHOD_POST);
    esp_http_client_set_header(http, "Content-Type", "application/octet-stream");
    if (esp_http_client_open(http, (int)bytes) == ESP_OK) {
        size_t sent = 0;
        while (sent < bytes) {
            int n = esp_http_client_write(http, (const char *)audio + sent, bytes - sent);
            if (n <= 0) {
                break;
            }
            sent += n;
        }
        ok = sent == bytes && play_response(http, codec);
        esp_http_client_close(http);
    }
    esp_http_client_cleanup(http);
    return ok;
}

void app_main(void)
{
    if (!strlen(CONFIG_VOICE_SSID) || strlen(CONFIG_VOICE_SSID) > 32 ||
        strlen(CONFIG_VOICE_PASSWORD) > 64 || strncmp(CONFIG_VOICE_ENDPOINT, "http://", 7)) {
        ESP_LOGE(TAG, "Set SSID, Wi-Fi password and http://HOST:PORT/turn in menuconfig");
        return;
    }
    connect_wifi();
    esp_codec_dev_handle_t codec = board_audio_open();
    int16_t *audio = malloc(MAX_FRAMES * FRAME_SAMPLES * sizeof(*audio));
    if (!codec || !audio) {
        ESP_LOGE(TAG, "Check codec configuration and free RAM (80000-byte recording buffer)");
        free(audio);
        return;
    }
    for (;;) {
        xEventGroupWaitBits(network, ONLINE, pdFALSE, pdTRUE, portMAX_DELAY);
        ESP_LOGI(TAG, "Ready");
        size_t bytes = capture(codec, audio);
        if (!bytes) {
            ESP_LOGE(TAG, "Microphone read failed");
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }
        ESP_LOGI(TAG, "Sending %u bytes", (unsigned)bytes);
        if (!exchange(codec, audio, bytes)) {
            ESP_LOGW(TAG, "Check local server URL, audio format and connection");
        }
        // Discard playback leakage and stale DMA data before listening again.
        for (int i = 0; i < END_SILENCE; ++i) {
            if (esp_codec_dev_read(codec, audio, FRAME_SAMPLES * sizeof(*audio)) != ESP_CODEC_DEV_OK) {
                break;
            }
        }
    }
}
