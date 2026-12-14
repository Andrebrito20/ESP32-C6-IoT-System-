#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_tls.h"
#include "esp_ota_ops.h"
#include <sys/param.h>
#include "st7735.h"
#include "driver/ledc.h"

/* ---- Components built by the group ---- */
#include "file_system.h"
#include "wifi_conection.h"
#include "https_web_server.h"
#include "DHT20.h"
#include "TFT_visor.h"
#include "ADC.h"
#include "mqtt_tls.h"
#include "led_status.h"
#include "settings.h"
#include "secure_data.h"
/* --------------------------------------- */

/* --- Queue for comunication between tasks*/
QueueHandle_t sensorQueue;
QueueHandle_t gpio_evt_queue;
QueueHandle_t mqtt_queue;

energy_mode_t energy_mode = ENERGY_SAVING_MODE;

static void IRAM_ATTR gpio_isr_handler(void *arg)
{
    int i = 1;
    xQueueSendFromISR(gpio_evt_queue, &i, NULL);
}

/* ---- TASKS ---- */
void reading_data_task(void *params)
{
    int t = *(int *)params;
    uint8_t *temp = malloc(sizeof(uint8_t) * 7);
    uint8_t config;
    i2c_master_bus_handle_t bus_handle;
    i2c_master_dev_handle_t dev_handle;

    i2c_master_init(&bus_handle, &dev_handle);
    ESP_LOGI(TAG_SENSOR, "I2C initialized successfully");

    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_ERROR_CHECK(DHT20_read_status(&config, &dev_handle));
    ESP_LOGI(TAG_SENSOR, "Initial config = 0x%02X", config);

    if (config != 0x18)
    {
        ESP_LOGE(TAG_SENSOR, "Error, wrong status");
    }

    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
        ESP_ERROR_CHECK(DHT20_read_temp(temp, &dev_handle));

        uint32_t humidity_hex = ((uint32_t)temp[1] << 12) | ((uint32_t)temp[2] << 4) | ((uint32_t)temp[3] >> 4);
        uint32_t temperature_hex = ((uint32_t)(temp[3] & 0x0F) << 16) | ((uint32_t)temp[4] << 8) | temp[5];

        float humidity = (humidity_hex / 1048576.0) * 100;
        float temperature = ((temperature_hex / 1048576.0) * 200) - 50;

        ESP_LOGI(TAG_SENSOR, "Temp: %.2f", temperature);
        ESP_LOGI(TAG_SENSOR, "Hum: %.2f", humidity);

        esp_err_t ret = write_log(&humidity, &temperature);
        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG_VISOR, "Error writing log on file");
            break;
        }

        QITEM item;

        item.temp = temperature;
        item.hum = humidity;

        QITEM dummy;
        if (xQueueSend(sensorQueue, &item, 0) != pdTRUE)
        {
            xQueueReceive(sensorQueue, &dummy, 0);
            xQueueSend(sensorQueue, &item, 0);
        }

        if (xQueueSend(mqtt_queue, &item, 0) != pdTRUE)
        {
            xQueueReceive(mqtt_queue, &dummy, portMAX_DELAY);
            xQueueSend(mqtt_queue, &item, portMAX_DELAY);
        }
        vTaskDelay(pdMS_TO_TICKS(1000) * t);
    }

    // Normally we never reach this, but here for completeness:
    free(temp);

    i2c_de_initialized(&bus_handle, &dev_handle);

    vTaskDelete(NULL);
}

void reading_brightness_level_task(void *params)
{
    adc_oneshot_unit_handle_t *adc1_handle = (adc_oneshot_unit_handle_t *)params;
    while (true)
    {
        float brightness;
        adc_read(adc1_handle, &brightness);

        if (energy_mode == ENERGY_SAVING_MODE)
        {
            brightness = brightness / 2.0f;
        }

        uint32_t br = (uint32_t)((float)max_duty * (brightness / 100.0f));
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, br);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

        vTaskDelay(pdMS_TO_TICKS(100));
    }
    vTaskDelete(NULL);
}

void print_task(void *params)
{
    while (1)
    {
        print_screen(energy_mode, &sensorQueue);
    }
}

void interrupt_task(void *params)
{
    uint32_t io_num;
    for (;;)
    {
        if (xQueueReceive(gpio_evt_queue, &io_num, portMAX_DELAY) && gpio_get_level(GPIO_NUM_1))
        {
            switch (energy_mode)
            {
            case ENERGY_SAVING_MODE:
                energy_mode = NORMAL_MODE;
                break;
            case NORMAL_MODE:
                energy_mode = ENERGY_SAVING_MODE;
                break;
            }
        }
    }
}

void mqtt_pub_task(void *params)
{
    QITEM values;
    while (1)
    {
        xEventGroupWaitBits(
            mqtt_event_group,
            MQTT_CONNECTED_BIT,
            pdFALSE,
            pdTRUE,
            portMAX_DELAY);

        xQueueReceive(mqtt_queue, &values, portMAX_DELAY);

        mqtt_data(mqtt_client, values.temp, values.hum);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/* ---- Main application ---- */
void app_main(void)
{
    led_status_init();

    esp_err_t ret = ESP_OK;

    adc_oneshot_unit_handle_t *adc1_handle = (adc_oneshot_unit_handle_t *)malloc(sizeof(adc_oneshot_unit_handle_t));

    gpio_config_t io_conf = {
        .pin_bit_mask = 1ULL << GPIO_NUM_1,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE};
    gpio_config(&io_conf);

    ret = mount_fs();
    if (ret != ESP_OK)
    {
        led_status_set(LED_STATE_ERROR);
        ESP_LOGE(TAG_VISOR, "Failed mounting file system");
        return;
    }

    // sign_factory_settings();

    if (verify_dactory_settings() != ESP_OK)
    {
        ESP_LOGE(TAG_SECURITY, "Invalid Factory Settings");
        return;
    }
    else
    {
        ESP_LOGI(TAG_SECURITY, "VALID Factory settings");
    }

    settings_init();

    // ret = s_example_read_file(MOUNT_POINT "/factory_settings.hmac");

    /*----------------------------------------------------*/

    ret = adc_ini(adc1_handle);

    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(esp_event_loop_create_default());

    if (CONFIG_LOG_MAXIMUM_LEVEL > CONFIG_LOG_DEFAULT_LEVEL)
    {
        esp_log_level_set("wifi", CONFIG_LOG_MAXIMUM_LEVEL);
    }

    start_https_webserver();

    ESP_LOGI(TAG_WIFI, "ESP_WIFI_MODE_AP");
    wifi_init(global_settings.u_s.mode);

    esp_log_level_set("*", ESP_LOG_INFO);
    esp_log_level_set("esp-tls", ESP_LOG_VERBOSE);
    esp_log_level_set("mqtt_client", ESP_LOG_VERBOSE);
    esp_log_level_set("mqtt_example", ESP_LOG_VERBOSE);
    esp_log_level_set("transport_base", ESP_LOG_VERBOSE);
    esp_log_level_set("transport", ESP_LOG_VERBOSE);
    esp_log_level_set("outbox", ESP_LOG_VERBOSE);

    mqtt_app_start();

    gpio_install_isr_service(0);
    gpio_isr_handler_add(GPIO_NUM_1, gpio_isr_handler, NULL);

    // start queue
    sensorQueue = xQueueCreate(10, sizeof(QITEM));
    gpio_evt_queue = xQueueCreate(1, sizeof(int));
    mqtt_queue = xQueueCreate(30, sizeof(QITEM));

    screen_init();

    xTaskCreate(&reading_brightness_level_task, "brightness_getter", 4096, (void *)adc1_handle, 2, NULL);
    xTaskCreate(&reading_data_task, "reader", 4096, (void *)&(global_settings.u_s.time), 2, NULL);
    xTaskCreate(&interrupt_task, "mode_switch", 2048, NULL, 1, NULL);
    xTaskCreate(&print_task, "print", 2048, NULL, 2, NULL);
    xTaskCreate(&mqtt_pub_task, "publish", 2048, NULL, 2, NULL);

    /*----------------------------------------------------*/
    // free(adc1_handle);
}
