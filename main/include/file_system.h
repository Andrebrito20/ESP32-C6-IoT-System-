#ifndef file_system
#define file_system

#include "esp_err.h"
#include "cJSON.h"
#include "sdkconfig.h"

static const char *TAG_VISOR = "TFT";
static const char *TAG_FILESYSTEM = "FILESYSTEM";

typedef enum
{
    FACTORY_SETTINGS = 0,
    USER_SETTINGS = 1,
} settings_t ;

#define MOUNT_POINT CONFIG_ESP_SDCARD_STORAGE
#define INTERNAL_STORAGE CONFIG_ESP_INTERNAL_STORAGE
#define MAX_CHAR_SIZE 64
#define MAX_FILE_SIZE 16

#define PIN_NUM_MISO 20
#define PIN_NUM_MOSI 19
#define PIN_NUM_CLK 21
#define PIN_NUM_CS 18
#define PIN_CS 22

#define SETTINGS_PATH (MOUNT_POINT "/user_settings.json") // settings.json

esp_err_t mount_fs();

esp_err_t s_example_read_file(const char *path);

esp_err_t read_settings(cJSON **json, settings_t settings);

esp_err_t write_log(float *hum, float *temp);

#endif // MACRO
