#ifndef esp_wifi_dc
#define esp_wifi_dc

static const char *TAG_WIFI = "wifi station";

#define ESP_MAXIMUM_RETRY CONFIG_ESP_MAXIMUM_RETRY

#define ESP_WIFI_SAE_MODE WPA3_SAE_PWE_BOTH
#define H2E_IDENTIFIER CONFIG_ESP_WIFI_PW_ID
#define ESP_WIFI_SCAN_AUTH_MODE_THRESHOLD WIFI_AUTH_WPA2_PSK

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT BIT1

typedef enum {
    AP_MODE = 0,
    STA_MODE = 1, 
} w_mode_t;

void wifi_init(w_mode_t mode);

#endif // esp_wifi_dc
