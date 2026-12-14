#include "settings.h"
#include "cJSON.h"
#include "file_system.h"
#include "string.h"

#include "settings.h"

settings global_settings;

esp_err_t settings_init()
{
    esp_err_t ret;
    cJSON *userSettings;
    ret = read_settings(&userSettings, USER_SETTINGS);
    cJSON *time = cJSON_GetObjectItem(userSettings, "time");
    cJSON *wifi_name = cJSON_GetObjectItem(userSettings, "wifi_name");
    cJSON *wifi_pass = cJSON_GetObjectItem(userSettings, "wifi_password");
    cJSON *broker_address = cJSON_GetObjectItem(userSettings, "mqtt_broker_address");
    cJSON *log_path = cJSON_GetObjectItem(userSettings, "log_path");
    cJSON *mode = cJSON_GetObjectItem(userSettings, "wifi_mode");

    cJSON *factorySettings;
    ret = read_settings(&factorySettings, FACTORY_SETTINGS);
    cJSON *id = cJSON_GetObjectItem(factorySettings, "id");
    cJSON *mac = cJSON_GetObjectItem(factorySettings, "mac");

    global_settings.f_s.id = id->valuestring;
    global_settings.f_s.mac = mac->valuestring;

    global_settings.u_s.time = time->valueint;
    global_settings.u_s.wifi_name = wifi_name->valuestring;
    global_settings.u_s.wifi_pass = wifi_pass->valuestring;
    global_settings.u_s.broker_address = broker_address->valuestring;
    global_settings.u_s.log_path = log_path->valuestring;

    if (!strcmp("AP", mode->valuestring))
    {
        global_settings.u_s.mode = AP_MODE;
    }
    else
    {
        global_settings.u_s.mode = STA_MODE;
    }

    return ret;
}