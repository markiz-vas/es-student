// pif.h // Подключение структур с данными протокольного интерфейса (libs/interfaces)
//Защита от повторного включения (англ. include guard) 
#pragma once

#include "pif/gpio-pif.h"
#include "pif/spi-pif.h"
#include "pif/time-pif.h"


typedef struct {
    spi_pif_t  spi;
    gpio_pif_t cs;
    gpio_pif_t dc;
    gpio_pif_t reset;
    gpio_pif_t backlight;
    time_pif_t time;
} pif_t;
