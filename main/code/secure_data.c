#include "secure_data.h"
#include "esp_log.h"
#include "esp_efuse.h"
#include "esp_efuse_table.h"
#include "mbedtls/md.h"
#include "file_system.h"
#include <string.h>
#include "settings.h"

static void compute_hmac(const uint8_t *msg, size_t msg_len, uint8_t *out_mac)
{
    const mbedtls_md_info_t *md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    mbedtls_md_hmac(md, efuse_key, SECRET_KEY_SIZE, msg, msg_len, out_mac);
}

static int hex_to_bytes(const char *hex, uint8_t *out)
{
    for (int i = 0; i < 32; i++)
    {
        if (sscanf(hex + (i * 2), "%2hhx", &out[i]) != 1)
        {
            return 1;
        }
    }
    return 0;
}

static esp_err_t init_key(void)
{
    static bool loaded = false;
    if (loaded)
        return ESP_OK;

    esp_err_t err = esp_efuse_read_block(EFUSE_BLOCK, efuse_key, 0, 256);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG_SECURITY, "Failed to read eFuse key");
        return err;
    }

    loaded = true;
    return ESP_OK;
}

esp_err_t secure_log_write(const char *msg)
{
    init_key();

    uint8_t mac[32];
    compute_hmac((uint8_t *)msg, strlen(msg), mac);

    char path[32];
    sprintf(path, MOUNT_POINT "%s", global_settings.u_s.log_path);
    FILE *f = fopen(path, "a");
    //FILE *f = fopen(MOUNT_POINT "/log.txt", "a");

    if (!f)
        return ESP_FAIL;

    fprintf(f, "%s\n", msg);
    for (int i = 0; i < 32; i++)
    {
        fprintf(f, "%02x", mac[i]);
    }
    fprintf(f, "\n");
    fclose(f);

    ESP_LOGI(TAG_SECURITY, "Secure log added.");
    return ESP_OK;
}

esp_err_t sign_factory_settings()
{
    init_key();

    esp_err_t ret = 0;

    FILE *f_settings = fopen(MOUNT_POINT "/factory_settings.json", "rb");

    char buffer[1024];
    fread(buffer, 1, sizeof(buffer), f_settings);

    fclose(f_settings);

    uint8_t mac[32];
    compute_hmac((uint8_t *)buffer, strlen(buffer), mac);

    FILE *f_mac = fopen(MOUNT_POINT "/factory_settings.hmac", "wb");
    for (int i = 0; i < 32; i++)
    {
        fprintf(f_mac, "0x%.2x", mac[i]);
    }
    fclose(f_mac);

    return ret;
}

esp_err_t verify_dactory_settings()
{
    init_key();

    char buffer[1024] = {0};

    FILE *f_settings = fopen(MOUNT_POINT "/factory_settings.json", "rb");
    if (!f_settings)
        return ESP_FAIL;

    size_t bytes_read = fread(buffer, 1, sizeof(buffer), f_settings);
    fclose(f_settings);

    uint8_t mac[32];
    compute_hmac((uint8_t *)buffer, strlen(buffer), mac);

    FILE *f_mac = fopen(MOUNT_POINT "/factory_settings.hmac", "rb");
    if (!f_mac)
        return ESP_FAIL;

    char stored_mac[32 * 4 + 1] = {0};
    size_t hmac_len = fread(stored_mac, 1, sizeof(stored_mac) - 1, f_mac);
    stored_mac[hmac_len] = '\0';
    fclose(f_mac);

    char computed_mac[32 * 4 + 1] = {0};
    for (int i = 0; i < 32; i++)
    {
        char tmp[5];
        snprintf(tmp, sizeof(tmp), "0x%.2x", mac[i]);
        strcat(computed_mac, tmp);
    }

    if (strcmp(computed_mac, stored_mac) != 0)
    {
        return ESP_FAIL; 
    }

    return ESP_OK;
}
