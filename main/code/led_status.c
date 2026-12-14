#include "led_status.h"
#include "led_strip.h"
#include "esp_log.h"



static led_strip_handle_t led_strip;

void led_status_init(void)
{
    led_strip_config_t strip_config = {
        .strip_gpio_num = LED_GPIO,
        .max_leds = 1,
    };

    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000, // 10 MHz
    };

    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));

    led_strip_clear(led_strip);
    led_status_set(LED_STATE_NORMAL);

    ESP_LOGI(TAG_LED, "LED inicializado");
}

void led_status_set(led_state_t state)
{
    uint8_t r = 0, g = 0, b = 0;

    switch (state)
    {
        case LED_STATE_NORMAL:     
            g = 16;
            break;

        case LED_STATE_TRANSMIT:   
            r = 16; g = 16;
            break;

        case LED_STATE_ERROR:      
            r = 16;
            break;
    }

    led_strip_set_pixel(led_strip, 0, r, g, b);
    led_strip_refresh(led_strip);
}
