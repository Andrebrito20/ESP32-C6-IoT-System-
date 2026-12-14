#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#include "ADC.h"

/* ---- Adc functions ---- */
esp_err_t adc_ini(adc_oneshot_unit_handle_t *adc1_handle)
{
    esp_err_t ret = ESP_OK;
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT,
    };

    ret = adc_oneshot_new_unit(&init_config1, adc1_handle);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_ADC, "Error while creating a new adc handler");
    }
    adc_oneshot_chan_cfg_t config = {
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    ret = adc_oneshot_config_channel(*adc1_handle, ADC_CHANNEL, &config);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_ADC, "Error while setting adc configuration");
    }
    return ret;
}

esp_err_t adc_read(adc_oneshot_unit_handle_t *adc1_handle, float *value)
{
    int adc_raw = 0;
    esp_err_t ret = adc_oneshot_read(*adc1_handle, ADC_CHANNEL, &adc_raw);

    *value = (adc_raw / 3342.0f) * 100;

    return ret;
}
