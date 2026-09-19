/*
 * Standalone public IP logger.
 *
 * Joins WiFi, then periodically asks an external service (api.ipify.org)
 * what public IP address this network is currently using, and appends a
 * timestamped line to /spiffs/ip_log.txt whenever it changes (plus an
 * occasional heartbeat line even if it hasn't). The log lives in the
 * "storage" SPIFFS partition, so it survives reboots and power loss.
 *
 * No PC needed after flashing - it just runs. Plug a serial monitor in at
 * any time to see the log printed (existing entries on boot, new ones live).
 */

#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_http_client.h"
#include "esp_spiffs.h"
#include "nvs_flash.h"

static const char *TAG = "ip_logger";

static const char *LOG_PATH = "/spiffs/ip_log.txt";
static const char *IP_CHECK_URL = "http://api.ipify.org/";

#define WIFI_CONNECTED_BIT BIT0

static EventGroupHandle_t s_wifi_event_group;
static int s_retry_num = 0;

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                                int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < CONFIG_IP_LOGGER_WIFI_MAX_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGW(TAG, "WiFi disconnected, retry %d/%d",
                     s_retry_num, CONFIG_IP_LOGGER_WIFI_MAX_RETRY);
        } else {
            ESP_LOGE(TAG, "WiFi connect failed after %d retries, rebooting",
                     CONFIG_IP_LOGGER_WIFI_MAX_RETRY);
            vTaskDelay(pdMS_TO_TICKS(5000));
            esp_restart();
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

static void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    wifi_config_t wifi_config = { 0 };
    snprintf((char *)wifi_config.sta.ssid, sizeof(wifi_config.sta.ssid), "%s", CONFIG_IP_LOGGER_WIFI_SSID);
    snprintf((char *)wifi_config.sta.password, sizeof(wifi_config.sta.password), "%s", CONFIG_IP_LOGGER_WIFI_PASSWORD);
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "connecting to WiFi SSID '%s'...", CONFIG_IP_LOGGER_WIFI_SSID);
    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
}

static void mount_spiffs(void)
{
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = "storage",
        .max_files = 2,
        .format_if_mount_failed = true,
    };
    ESP_ERROR_CHECK(esp_vfs_spiffs_register(&conf));

    size_t total = 0, used = 0;
    if (esp_spiffs_info(conf.partition_label, &total, &used) == ESP_OK) {
        ESP_LOGI(TAG, "SPIFFS mounted: %u/%u bytes used", (unsigned)used, (unsigned)total);
    }
}

static void sync_time(void)
{
    ESP_LOGI(TAG, "syncing time over SNTP...");
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    esp_netif_sntp_init(&config);
    if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(10000)) != ESP_OK) {
        ESP_LOGW(TAG, "SNTP sync timed out, timestamps may be wrong until it catches up");
    }
}

static void format_timestamp(char *out, size_t out_len)
{
    time_t now;
    struct tm timeinfo;
    time(&now);
    gmtime_r(&now, &timeinfo);
    strftime(out, out_len, "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
}

typedef struct {
    char *buf;
    size_t buf_len;
    size_t written;
} http_resp_buf_t;

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    if (evt->event_id == HTTP_EVENT_ON_DATA) {
        http_resp_buf_t *resp = (http_resp_buf_t *)evt->user_data;
        size_t space = resp->buf_len - 1 - resp->written;
        size_t to_copy = evt->data_len < space ? evt->data_len : space;
        if (to_copy > 0) {
            memcpy(resp->buf + resp->written, evt->data, to_copy);
            resp->written += to_copy;
            resp->buf[resp->written] = '\0';
        }
    }
    return ESP_OK;
}

/* Fetches the current public IP as a string into out_ip. Returns true on success. */
static bool get_public_ip(char *out_ip, size_t out_len)
{
    char resp_buf[64] = { 0 };
    http_resp_buf_t resp = { .buf = resp_buf, .buf_len = sizeof(resp_buf), .written = 0 };

    esp_http_client_config_t config = {
        .url = IP_CHECK_URL,
        .event_handler = http_event_handler,
        .user_data = &resp,
        .timeout_ms = 10000,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);

    bool ok = false;
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        if (status == 200 && resp.written > 0) {
            snprintf(out_ip, out_len, "%s", resp_buf);
            ok = true;
        } else {
            ESP_LOGW(TAG, "unexpected HTTP status %d from IP check", status);
        }
    } else {
        ESP_LOGW(TAG, "HTTP request failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return ok;
}

static void append_log_entry(const char *timestamp, const char *ip, bool is_heartbeat)
{
    FILE *f = fopen(LOG_PATH, "a");
    if (!f) {
        ESP_LOGE(TAG, "failed to open %s for append", LOG_PATH);
        return;
    }
    fprintf(f, "%s %s%s\n", timestamp, ip, is_heartbeat ? " (unchanged)" : "");
    fclose(f);

    ESP_LOGI(TAG, "logged: %s %s%s", timestamp, ip, is_heartbeat ? " (unchanged)" : "");
}

static void print_existing_log(void)
{
    FILE *f = fopen(LOG_PATH, "r");
    if (!f) {
        ESP_LOGI(TAG, "no existing log yet at %s", LOG_PATH);
        return;
    }
    ESP_LOGI(TAG, "--- existing log: %s ---", LOG_PATH);
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        printf("%s", line);
    }
    ESP_LOGI(TAG, "--- end of existing log ---");
    fclose(f);
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    mount_spiffs();
    print_existing_log();

    wifi_init_sta();
    sync_time();

    char last_ip[64] = { 0 };
    int polls_since_log = 0;
    const int poll_interval_sec = CONFIG_IP_LOGGER_POLL_INTERVAL_SEC;
    const int heartbeat_polls = CONFIG_IP_LOGGER_HEARTBEAT_INTERVAL_SEC > 0
        ? (CONFIG_IP_LOGGER_HEARTBEAT_INTERVAL_SEC / poll_interval_sec) : 0;

    while (1) {
        xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);

        char ip[64];
        if (get_public_ip(ip, sizeof(ip))) {
            char timestamp[32];
            format_timestamp(timestamp, sizeof(timestamp));

            bool changed = strcmp(ip, last_ip) != 0;
            bool heartbeat_due = heartbeat_polls > 0 && polls_since_log >= heartbeat_polls;

            if (changed || heartbeat_due) {
                append_log_entry(timestamp, ip, !changed);
                strncpy(last_ip, ip, sizeof(last_ip) - 1);
                polls_since_log = 0;
            } else {
                polls_since_log++;
                ESP_LOGI(TAG, "public IP unchanged (%s), not logging this check", ip);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(poll_interval_sec * 1000));
    }
}
