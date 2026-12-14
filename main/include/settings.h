#ifndef settings_h
#define settings_h
#include "esp_err.h"
#include "wifi_conection.h"

typedef struct _user_settings user_settings;
typedef struct _factory_settings factory_settings;
typedef struct _settings settings;

extern settings global_settings;

struct _user_settings
{
    int time;
    char *wifi_name;
    char *wifi_pass;
    char *broker_address;
    char *log_path;
    w_mode_t mode;
};

struct _factory_settings
{
    char *id;
    char *mac;
};

struct _settings
{
    user_settings u_s;
    factory_settings f_s;
};

esp_err_t settings_init();

#endif