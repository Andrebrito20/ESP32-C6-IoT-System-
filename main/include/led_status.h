#ifndef LED_STATUS_H
#define LED_STATUS_H

#define LED_GPIO 8


static const char *TAG_LED = "LED_STATUS";



typedef enum{
    LED_STATE_NORMAL,
    LED_STATE_TRANSMIT,
    LED_STATE_ERROR
} led_state_t;

void led_status_init(void);
void led_status_set(led_state_t state);

#endif