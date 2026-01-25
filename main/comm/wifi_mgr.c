#include "wifi_mgr.h"
#include "mqtt_mgr.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"

#include "nvs.h"
#include "nvs_flash.h"
#include "esp_http_server.h"
#include "driver/gpio.h"

#include <string.h>

static const char *TAG = "WIFI_MGR";

#define NVS_NS "wifi_cfg"
#define MAX_SSID_LEN 32
#define MAX_PASS_LEN 64

#define BUTTON_PRESS_TIME 5000
#define CHECK_INTERVAL_MS 50

static bool wifi_connected = false;

static const char *html_form =
    "<!DOCTYPE html>"
    "<html>"
    "<body>"
    "<h2>WiFi setup</h2>"
    "<form method='POST' action='/save'>"
    "SSID:<br><input name='ssid'><br>"
    "Password:<br><input name='pass' type='password'><br><br>"
    "<input type='submit' value='Save'>"
    "</form>"
    "</body>"
    "</html>";

static esp_err_t root_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html_form, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t save_post_handler(httpd_req_t *req)
{
    char buf[128];
    int total = req->content_len;
    int received = 0;

    while (received < total && received < sizeof(buf) - 1)
    {
        int len = httpd_req_recv(req, buf + received,
                                 sizeof(buf) - 1 - received);
        if (len <= 0)
            return ESP_FAIL;
        received += len;
    }
    buf[received] = 0;

    char ssid[32], pass[64];

    httpd_query_key_value(buf, "ssid", ssid, sizeof(ssid));
    httpd_query_key_value(buf, "pass", pass, sizeof(pass));

    ESP_LOGI(TAG, "Got SSID=%s PASS=%s", ssid, pass);

    wifi_manager_save_credentials(ssid, pass);

    httpd_resp_sendstr(req, "Saved. Rebooting...");

    vTaskDelay(pdMS_TO_TICKS(1000));
    esp_restart();

    return ESP_OK;
}
static httpd_handle_t server = NULL;

static void start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_start(&server, &config);

    httpd_uri_t root = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = root_get_handler};

    httpd_uri_t save = {
        .uri = "/save",
        .method = HTTP_POST,
        .handler = save_post_handler};

    httpd_register_uri_handler(server, &root);
    httpd_register_uri_handler(server, &save);
}

static esp_err_t load_credentials(char *ssid, size_t ssid_len,
                                  char *pass, size_t pass_len)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(NVS_NS, NVS_READONLY, &nvs);
    if (err != ESP_OK)
        return err;

    size_t s1 = ssid_len;
    size_t s2 = pass_len;

    err = nvs_get_str(nvs, "ssid", ssid, &s1);
    if (err != ESP_OK)
    {
        nvs_close(nvs);
        return err;
    }

    err = nvs_get_str(nvs, "pass", pass, &s2);
    nvs_close(nvs);
    return err;
}

esp_err_t wifi_manager_save_credentials(const char *ssid,
                                        const char *password)
{
    nvs_handle_t nvs;
    ESP_ERROR_CHECK(nvs_open(NVS_NS, NVS_READWRITE, &nvs));

    ESP_ERROR_CHECK(nvs_set_str(nvs, "ssid", ssid));
    ESP_ERROR_CHECK(nvs_set_str(nvs, "pass", password));
    ESP_ERROR_CHECK(nvs_commit(nvs));

    nvs_close(nvs);
    ESP_LOGI(TAG, "WiFi credentials saved");
    return ESP_OK;
}

esp_err_t wifi_manager_clear_credentials(void)
{
    nvs_handle_t nvs;
    ESP_ERROR_CHECK(nvs_open(NVS_NS, NVS_READWRITE, &nvs));
    ESP_ERROR_CHECK(nvs_erase_all(nvs));
    ESP_ERROR_CHECK(nvs_commit(nvs));
    nvs_close(nvs);

    ESP_LOGI(TAG, "WiFi credentials cleared");
    return ESP_OK;
}

static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        ESP_LOGW(TAG, "Disconnected, retrying...");
        wifi_connected = false;
        esp_wifi_connect();
    }

    if (event_base == IP_EVENT &&
        event_id == IP_EVENT_STA_GOT_IP)
    {
        ESP_LOGI(TAG, "Connected to WiFi");
        wifi_connected = true;
        mqtt_start();
    }
}

static esp_err_t start_wifi_sta(const char *ssid,
                                const char *password)
{
    wifi_config_t cfg = {0};
    strncpy((char *)cfg.sta.ssid, ssid, sizeof(cfg.sta.ssid));
    strncpy((char *)cfg.sta.password, password, sizeof(cfg.sta.password));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());

    return ESP_OK;
}

esp_err_t wifi_manager_start_config_ap(void)
{
    ESP_LOGI(TAG, "Starting configuration AP");

    wifi_config_t ap_cfg = {
        .ap = {
            .ssid = "ESP32-SETUP",
            .ssid_len = 0,
            .password = "12345678",
            .max_connection = 1,
            .authmode = WIFI_AUTH_WPA2_PSK}};

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());
    start_webserver();

    return ESP_OK;
}

esp_err_t wifi_manager_init(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    char ssid[MAX_SSID_LEN];
    char pass[MAX_PASS_LEN];

    if (load_credentials(ssid, sizeof(ssid),
                         pass, sizeof(pass)) == ESP_OK)
    {
        ESP_LOGI(TAG, "Found saved WiFi config");
        return start_wifi_sta(ssid, pass);
    }

    ESP_LOGW(TAG, "No WiFi config found");
    return wifi_manager_start_config_ap();
}

void wifi_manager_request_reconfig(void)
{
    ESP_LOGW(TAG, "WiFi reconfiguration requested");
    wifi_manager_clear_credentials();
    wifi_manager_start_config_ap();
}

bool wifi_is_connected(void)
{
    return wifi_connected;
}
