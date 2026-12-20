// pif.h // Подключение структур с данными протокольного интерфейса (libs/interfaces)
//Защита от повторного включения (англ. include guard) 
#pragma once

#include "pif/gpio-pif.h"   // Интерфейс платформы по работе с выводами gpio
#include "pif/spi-pif.h"    // Интерфейс платформы по работе с протоколом spi
#include "pif/i2c-pif.h"    // Интерфейс платформы по работе с протоколом ipc
#include "pif/time-pif.h"   // Интерфейс платформы по работе со встроенным монотонным временем

// Общая структура со всеми доступными интерфейсами
typedef struct {
    i2c_pif_t  i2c;         // Протокол i2c0    // Датчик BME280
    spi_pif_t  spi;         // Протокол spi0    // Экран ILI9341
    gpio_pif_t cs;          // Вывод cs         // Экран ILI9341
    gpio_pif_t dc;          // Вывод dc         // Экран ILI9341
    gpio_pif_t reset;       // Вывод reset      // Экран ILI9341
    gpio_pif_t backlight;   // Вывод backlight  // Экран ILI9341
    time_pif_t time;        // Протокол монотонного времени
    gpio_pif_t led;         // Вывод led        // Светодиод
} pif_t;
