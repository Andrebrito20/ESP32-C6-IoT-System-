#if !defined(ADC_h)
#define ADC_h
#include "esp_adc/adc_oneshot.h"

static const char *TAG_ADC = "ADC";

#define ADC_CHANNEL ADC_CHANNEL_0
#define ADC_UNIT ADC_UNIT_1
#define ADC_ATTEN ADC_ATTEN_DB_12

esp_err_t adc_ini(adc_oneshot_unit_handle_t *adc1_handle);

esp_err_t adc_read(adc_oneshot_unit_handle_t *adc1_handle, float *value);

#endif // ADC_h
