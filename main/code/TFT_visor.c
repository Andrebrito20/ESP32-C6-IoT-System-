#include "TFT_visor.h"
#include "st7735.h"
#include "led_status.h"
#include "file_system.h"
#include "esp_log.h"
#include "driver/ledc.h"
#include "settings.h"
#include "mqtt_tls.h"
#include "esp_timer.h"

uint32_t max_duty = 0;

void screen_init()
{

    ESP_LOGI(TAG_VISOR, "=================================");
    ESP_LOGI(TAG_VISOR, "Iniciando Display ST7735S Demo");
    ESP_LOGI(TAG_VISOR, "=================================");

    // 1. Configuração do Driver ST7735
    st7735_config_t cfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .cs_io_num = PIN_CS,
        .dc_io_num = 2,
        .rst_io_num = 3,
        .bl_io_num = 15,
        .host_id = SPI2_HOST};

    // 2. Inicialização do Hardware
    if (st7735_init(&cfg) != ESP_OK)
    {
        led_status_set(LED_STATE_ERROR);
        ESP_LOGE(TAG_VISOR, "Falha critica na inicializacao do display!");
        return;
    }
    ESP_LOGI(TAG_VISOR, "Display inicializado com sucesso!");

    st7735_fill_screen(ST7735_BLACK);

    ledc_timer_config_t ledc_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_13_BIT,
        .timer_num = LEDC_TIMER_1,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK};
    ledc_timer_config(&ledc_timer);

    ledc_channel_config_t ledc_channel = {
        .gpio_num = GPIO_NUM_15,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_1,
        .duty = 0,
        .hpoint = 0};
    ledc_channel_config(&ledc_channel);
    max_duty = (1 << LEDC_TIMER_13_BIT) - 1;
}

void print_screen(energy_mode_t mode, QueueHandle_t *Queue)
{
    char buffer[32];
    QueueHandle_t sensorQueue = *Queue;
    switch (mode)
    {
    case NORMAL_MODE:
        st7735_draw_string(25, 0, global_settings.f_s.id, ST7735_BLUE, ST7735_BLACK, 1);

        st7735_fill_rect(0, 14, WIDTH, 1, ST7735_WHITE);
        st7735_fill_rect(80, 14, 1, HEIGHT, ST7735_WHITE);
        st7735_fill_rect(0, 30, WIDTH, 1, ST7735_WHITE);

        st7735_draw_string(10, 17, "FUNC", ST7735_WHITE, ST7735_BLACK, 1);
        st7735_draw_string((WIDTH / 2) + 10, 17, "STATE", ST7735_WHITE, ST7735_BLACK, 1);

        st7735_draw_string(10, 34, "WIFI", ST7735_GREEN, ST7735_BLACK, 1);
        st7735_draw_string(10, 48, "BROKER", ST7735_GREEN, ST7735_BLACK, 1);
        st7735_draw_string(10, 62, "TIME", ST7735_GREEN, ST7735_BLACK, 1);

        st7735_fill_rect((WIDTH / 2) + 1, 32, (WIDTH / 2) - 1, HEIGHT - 31, ST7735_BLACK);

        if (xEventGroupGetBits(mqtt_event_group))
        {
            st7735_draw_string((WIDTH / 2) + 10, 48, "CONECTED", ST7735_GREEN, ST7735_BLACK, 1);
        }
        else
        {
            st7735_draw_string((WIDTH / 2) + 10, 48, "DISCONECTED", ST7735_RED, ST7735_BLACK, 1);
        }
        uint64_t uptime_sec = esp_timer_get_time() / 1000000ULL;
        snprintf(buffer, sizeof(buffer), "%llu", uptime_sec);
        st7735_draw_string((WIDTH / 2) + 10, 62, buffer, ST7735_WHITE, ST7735_BLACK, 1);

        break;

    case ENERGY_SAVING_MODE:

        st7735_draw_string(25, 0, global_settings.f_s.id, ST7735_BLUE, ST7735_BLACK, 1);

        st7735_fill_rect(0, 14, WIDTH, 1, ST7735_WHITE);
        st7735_fill_rect(80, 14, 1, HEIGHT, ST7735_WHITE);
        st7735_fill_rect(0, 30, WIDTH, 1, ST7735_WHITE);

        st7735_draw_string(10, 17, "SENSOR", ST7735_WHITE, ST7735_BLACK, 1);
        st7735_draw_string((WIDTH / 2) + 10, 17, "VALUE", ST7735_WHITE, ST7735_BLACK, 1);

        st7735_draw_string(10, 34, "TEMP", ST7735_GREEN, ST7735_BLACK, 1);
        st7735_draw_string(10, 48, "HUMD", ST7735_GREEN, ST7735_BLACK, 1);
        st7735_draw_string(10, 62, "STAT", ST7735_GREEN, ST7735_BLACK, 1);

        QITEM item_buffer;

        xQueueReceive(sensorQueue, &item_buffer, portMAX_DELAY);
        st7735_fill_rect((WIDTH / 2) + 1, 32, (WIDTH / 2) - 1, HEIGHT - 31, ST7735_BLACK);
        snprintf(buffer, sizeof(buffer), "%.1f", item_buffer.temp);
        st7735_draw_string((WIDTH / 2) + 10, 34, buffer, ST7735_GREEN, ST7735_BLACK, 1);

        snprintf(buffer, sizeof(buffer), "%.1f", item_buffer.hum);
        st7735_draw_string((WIDTH / 2) + 10, 48, buffer, ST7735_GREEN, ST7735_BLACK, 1);

        if (item_buffer.temp < 20)
        {
            st7735_draw_string((WIDTH / 2) + 10, 62, "COLD", ST7735_BLUE, ST7735_BLACK, 1);
        }
        else if (item_buffer.temp > 30)
        {
            st7735_draw_string((WIDTH / 2) + 10, 62, "HOT", ST7735_RED, ST7735_BLACK, 1);
        }
        else
        {
            st7735_draw_string((WIDTH / 2) + 10, 62, "NORMAL", ST7735_WHITE, ST7735_BLACK, 1);
        }

        break;
    default:
        break;
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
}
