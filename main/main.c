#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "esp_netif.h"
#include "esp_http_server.h"

#define WIFI_SSID "ESP32_OLED"
#define WIFI_PASS "12345678"

static const char *TAG = "WEB_SERVER";

static esp_err_t index_handler(httpd_req_t *req)
{
    extern const unsigned char index_html_start[] asm("_binary_index_html_start");
    extern const unsigned char index_html_end[] asm("_binary_index_html_end");

    size_t index_html_len = index_html_end - index_html_start;

    httpd_resp_send(req, (const char *)index_html_start, index_html_len);

    return ESP_OK;
}

static esp_err_t display_handler(httpd_req_t *req)
{
    char query[100];
    char msg[50];

    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK)
    {
        if (httpd_query_key_value(query, "msg", msg, sizeof(msg)) == ESP_OK)
        {
            ESP_LOGI(TAG, "Message received: %s", msg);

        }
    }

    httpd_resp_send(req, "OK", HTTPD_RESP_USE_STRLEN);

    return ESP_OK;
}

static httpd_handle_t start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK)
    {

        httpd_uri_t index = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = index_handler
        };

        httpd_uri_t display = {
            .uri = "/display",
            .method = HTTP_GET,
            .handler = display_handler
        };

        httpd_register_uri_handler(server, &index);
        httpd_register_uri_handler(server, &display);
    }

    return server;
}

static void wifi_init_softap(void)
{
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = WIFI_SSID,
            .ssid_len = strlen(WIFI_SSID),
            .password = WIFI_PASS,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        },
    };

    if (strlen(WIFI_PASS) == 0)
    {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }

    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
    esp_wifi_start();

    ESP_LOGI(TAG, "WiFi hotspot started");
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        nvs_flash_erase();
        nvs_flash_init();
    }

    esp_netif_init();
    esp_event_loop_create_default();

    wifi_init_softap();

    start_webserver();

    ESP_LOGI(TAG, "Server started. Open http://192.168.4.1");
}