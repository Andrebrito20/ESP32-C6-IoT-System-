#ifndef https_web_server_h
#define https_web_server_h

#include "sdkconfig.h"

static const char *TAG_HTTPS_SEVER = "HTTPS";

#define INTERNAL_STORAGE CONFIG_ESP_INTERNAL_STORAGE

void start_https_webserver();

#endif
