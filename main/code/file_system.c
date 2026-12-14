#include <stdio.h>
#include <dirent.h>
#include "esp_log.h"
#include "sdmmc_cmd.h"
#include "cJSON.h"
#include "esp_vfs_fat.h"
#include "sdkconfig.h"
#include "esp_timer.h"
#include "secure_data.h"

#include "file_system.h"
#include "settings.h"

/* ---- Mount file system with sdcard ---- */
esp_err_t mount_fs()
{
    sdmmc_card_t *card = NULL;
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    FATFS *storage = NULL;
    static wl_handle_t s_wl_handle = WL_INVALID_HANDLE;
    esp_err_t ret;

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024};
    const char mount_point[] = MOUNT_POINT;

    spi_bus_config_t bus_cfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MISO,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };

    const esp_vfs_fat_mount_config_t storage_config = {
        .max_files = 2,
        .format_if_mount_failed = false,
        .allocation_unit_size = CONFIG_WL_SECTOR_SIZE,
        .use_one_fat = false,
    };

    ret = esp_vfs_fat_spiflash_mount_rw_wl(INTERNAL_STORAGE, "storage", &storage_config, &s_wl_handle);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_FILESYSTEM, "Failed to mount FATFS (%s)", esp_err_to_name(ret));
        return ret;
    }

    ret = spi_bus_initialize(host.slot, &bus_cfg, SDSPI_DEFAULT_DMA);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_VISOR, "Failed to initialize bus. ->%s", esp_err_to_name(ret));
        return ret;
    }

    // This initializes the slot without card detect (CD) and write protect (WP) signals.
    // Modify slot_config.gpio_cd and slot_config.gpio_wp if your board has these signals.
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = PIN_NUM_CS;
    slot_config.host_id = host.slot;

    ESP_LOGI(TAG_VISOR, "Mounting filesystem");
    ret = esp_vfs_fat_sdspi_mount(mount_point, &host, &slot_config, &mount_config, &card);

    if (ret != ESP_OK)
    {
        if (ret == ESP_FAIL)
        {
            ESP_LOGE(TAG_VISOR, "Failed to mount filesystem. "
                                "If you want the card to be formatted, set the CONFIG_EXAMPLE_FORMAT_IF_MOUNT_FAILED menuconfig option.->%s",
                     esp_err_to_name(ret));
            return ret;
        }
        else
        {
            ESP_LOGE(TAG_VISOR, "Failed to initialize the card (%s). "
                                "Make sure SD card lines have pull-up resistors in place.->%s",
                     esp_err_to_name(ret),
                     esp_err_to_name(ret));
            return ret;
        }
    }
    ESP_LOGI(TAG_VISOR, "Filesystem mounted");
    return ESP_OK;
}

/* ---- SD Card reading and writing ---- */
esp_err_t s_example_read_file(const char *path)
{
    DIR *dir = opendir(MOUNT_POINT);
    if (dir)
    {
        struct dirent *ent;
        ESP_LOGI(TAG_VISOR, "Files on %s:", INTERNAL_STORAGE);
        while ((ent = readdir(dir)) != NULL)
        {
            ESP_LOGI(TAG_VISOR, "  %s", ent->d_name);
        }
        closedir(dir);
    }
    else
    {
        ESP_LOGE(TAG_VISOR, "Failed to open directory");
    }
    ESP_LOGI(TAG_VISOR, "Reading file %s", path);
    FILE *f = fopen(path, "r");
    if (f == NULL)
    {
        ESP_LOGE(TAG_VISOR, "Failed to open file for reading");
        return ESP_FAIL;
    }
    char line[MAX_FILE_SIZE][MAX_CHAR_SIZE];
    uint8_t n = 0;

    while (fgets(line[n], sizeof(line[n]), f) && n < MAX_FILE_SIZE)
    {
        char *pos = strchr(line[n], '\n');
        if (pos)
        {
            *pos = '\0';
        }
        ESP_LOGI(TAG_VISOR, "Read from file: '%s'", line[n]);
    }

    fclose(f);

    return ESP_OK;
}

esp_err_t read_settings(cJSON **json, settings_t settings)
{
    ESP_LOGI(TAG_VISOR, "Reading settings %s", SETTINGS_PATH);
    FILE *f;
    switch (settings)
    {
    case USER_SETTINGS:
        f = fopen(SETTINGS_PATH, "r");
        break;
    case FACTORY_SETTINGS:
        f = fopen(MOUNT_POINT "/factory_settings.json", "r");
        break;
    default:
        f = NULL;
        break;
    }

    if (f == NULL)
    {
        ESP_LOGE(TAG_VISOR, "Failed to open settings for reading");
        return ESP_FAIL;
    }
    ESP_LOGI(TAG_VISOR, "Settings file opened");
    char buffer[1024];
    int len = fread(buffer, 1, sizeof(buffer), f);

    ESP_LOGI(TAG_VISOR, "Settings read");
    *json = cJSON_Parse(buffer);
    if (json == NULL)
    {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL)
        {
            printf("Error: %s\n", error_ptr);
        }
        cJSON_Delete(*json);
        return 1;
    }
    fclose(f);
    ESP_LOGI(TAG_VISOR, "Settings json created");

    return ESP_OK;
}

esp_err_t write_log(float *hum, float *temp)
{

    char *data = malloc(sizeof(char) * 100);
    int64_t time = esp_timer_get_time();
    sprintf(data, "Humidity: %.2f ::: Temperature: %.2f ::: Time: %lld", *hum, *temp, time);
    secure_log_write(data);
    //fprintf(f, data);

    ESP_LOGI(TAG_VISOR, "Log written");

    free(data);
    return ESP_OK;
}
