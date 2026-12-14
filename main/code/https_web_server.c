#include <esp_https_server.h>
#include "esp_log.h"
#include "esp_wifi.h"
#include "led_status.h"
#include "esp_timer.h"

#include "https_web_server.h"
#include "settings.h"
#include "file_system.h"

/* ---- HTTPS web server handling ---- */
static esp_err_t config_page_get_handler(httpd_req_t *req)
{
    led_status_set(LED_STATE_TRANSMIT);
    FILE *config_page = fopen(INTERNAL_STORAGE "/html/index.html", "r");
    char buffer[2048];
    fread(buffer, 1, sizeof(buffer), config_page);
    fclose(config_page);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, buffer, HTTPD_RESP_USE_STRLEN);
    led_status_set(LED_STATE_NORMAL);
    return ESP_OK;
}

static esp_err_t config_page_css_get_handler(httpd_req_t *req)
{
    led_status_set(LED_STATE_TRANSMIT);
    FILE *config_page_css = fopen(INTERNAL_STORAGE "/html/index.css", "r");
    char buffer[2048];
    fread(buffer, 1, sizeof(buffer), config_page_css);
    fclose(config_page_css);
    httpd_resp_set_type(req, "text/css");
    httpd_resp_send(req, buffer, HTTPD_RESP_USE_STRLEN);
    led_status_set(LED_STATE_NORMAL);
    return ESP_OK;
}

static esp_err_t config_page_js_get_handler(httpd_req_t *req)
{
    led_status_set(LED_STATE_TRANSMIT);
    FILE *config_page_css = fopen(INTERNAL_STORAGE "/html/index.js", "r");
    char buffer[4096];
    fread(buffer, 1, sizeof(buffer), config_page_css);
    fclose(config_page_css);
    httpd_resp_set_type(req, "application/javascript");
    httpd_resp_send(req, buffer, HTTPD_RESP_USE_STRLEN);
    led_status_set(LED_STATE_NORMAL);
    return ESP_OK;
}

static esp_err_t config_endpoint_get_handler(httpd_req_t *req)
{
    led_status_set(LED_STATE_TRANSMIT);
    char *content = (char *)malloc(req->content_len + 1);
    int ret = httpd_req_recv(req, content, req->content_len);
    if (ret <= 0)
    {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT)
        {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }

    content[ret] = '\0';
    ESP_LOGI("POST", "Received new settings (%d bytes)", ret);

    FILE *f = fopen(MOUNT_POINT "/user_settings.json", "w");

    if (f)
    {
        fprintf(f, "%s", content);
        fclose(f);
    }else
    {
        ESP_LOGE(TAG_HTTPS_SEVER, "File not found");
        fclose(f);
    }
    

    const char resp[] = "POST received";
    httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
    free(content);
    led_status_set(LED_STATE_NORMAL);

    esp_restart();
    return ESP_OK;
}

static const httpd_uri_t config_page = {
    .uri = "/configpage",
    .method = HTTP_GET,
    .handler = config_page_get_handler};

static const httpd_uri_t config_page_css = {
    .uri = "/configpage/index.css",
    .method = HTTP_GET,
    .handler = config_page_css_get_handler};

static const httpd_uri_t config_page_js = {
    .uri = "/configpage/index.js",
    .method = HTTP_GET,
    .handler = config_page_js_get_handler};

static const httpd_uri_t config_endpoint = {
    .uri = "/config",
    .method = HTTP_POST,
    .handler = config_endpoint_get_handler};

static httpd_handle_t start_webserver(void)
{
    httpd_handle_t server = NULL;

    // Start the httpd server
    ESP_LOGI(TAG_HTTPS_SEVER, "Starting server");

    httpd_ssl_config_t conf = HTTPD_SSL_CONFIG_DEFAULT();

    extern const unsigned char servercert_start[] asm("_binary_servercert_pem_start");
    extern const unsigned char servercert_end[] asm("_binary_servercert_pem_end");
    conf.servercert = servercert_start;
    conf.servercert_len = servercert_end - servercert_start;

    extern const unsigned char prvtkey_pem_start[] asm("_binary_prvtkey_pem_start");
    extern const unsigned char prvtkey_pem_end[] asm("_binary_prvtkey_pem_end");
    conf.prvtkey_pem = prvtkey_pem_start;
    conf.prvtkey_len = prvtkey_pem_end - prvtkey_pem_start;

    esp_err_t ret = httpd_ssl_start(&server, &conf);
    if (ESP_OK != ret)
    {
        ESP_LOGI(TAG_HTTPS_SEVER, "Error starting server!");
        return NULL;
    }

    // Set URI handlers
    ESP_LOGI(TAG_HTTPS_SEVER, "Registering URI handlers");
    httpd_register_uri_handler(server, &config_page);
    httpd_register_uri_handler(server, &config_page_css);
    httpd_register_uri_handler(server, &config_page_js);
    httpd_register_uri_handler(server, &config_endpoint);
    return server;
}

static esp_err_t stop_webserver(httpd_handle_t server)
{
    // Stop the httpd server
    return httpd_ssl_stop(server);
}

static void disconnect_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    httpd_handle_t *server = (httpd_handle_t *)arg;
    if (*server)
    {
        if (stop_webserver(*server) == ESP_OK)
        {
            *server = NULL;
        }
        else
        {
            ESP_LOGE(TAG_HTTPS_SEVER, "Failed to stop https server");
        }
    }
}

static void connect_handler(void *arg, esp_event_base_t event_base,
                            int32_t event_id, void *event_data)
{
    httpd_handle_t *server = (httpd_handle_t *)arg;
    if (*server == NULL)
    {
        *server = start_webserver();
    }
}

void start_https_webserver()
{
    static httpd_handle_t server = NULL;

    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &connect_handler, &server));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &disconnect_handler, &server));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_AP_START, &connect_handler, &server));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_AP_STOP, &disconnect_handler, &server));
}
