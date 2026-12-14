#ifndef SECURE_DATA_H
#define SECURE_DATA_H
#include <stdint.h>
#include "esp_err.h"

// Logs
esp_err_t secure_log_write(const char *msg);

esp_err_t sign_factory_settings();

esp_err_t verify_dactory_settings();

#define EFUSE_BLOCK   EFUSE_BLK_KEY5
#define SECRET_KEY_SIZE 32

static const char *TAG_SECURITY = "SECURE_DATA";

static uint8_t efuse_key[SECRET_KEY_SIZE];

#endif