#ifndef mqtt_tls
#define mqtt_tls

#include "mqtt_client.h"
#include "sdkconfig.h"
#include "freertos/event_groups.h"

#define MQTT_CONNECTED_BIT BIT0

extern EventGroupHandle_t mqtt_event_group;
extern uint8_t conected;

static const char *TAG_MQTT = "mqtts";

// MQTT cert specifics
extern const uint8_t mosquitto_org_crt_start[]   asm("_binary_mosquitto_org_crt_start");
extern const uint8_t mosquitto_org_crt_end[]   asm("_binary_mosquitto_org_crt_end");

extern esp_mqtt_client_handle_t mqtt_client; 

void mqtt_app_start(void);

void mqtt_data(esp_mqtt_client_handle_t client, float temperature, float humidity);

#endif