#ifndef TFT_visor_h
#define TFT_visor_h

#include "st7735.h"

typedef enum
{
    NORMAL_MODE = 0,
    ENERGY_SAVING_MODE = 1
} energy_mode_t;

struct _qITEM
{
    float hum;
    float temp;
};

uint32_t extern max_duty;

#define WIDTH ST7735_WIDTH
#define HEIGHT ST7735_HEIGHT

#define QITEM struct _qITEM

void screen_init();

void print_screen(energy_mode_t mode, QueueHandle_t *Queue);

#endif