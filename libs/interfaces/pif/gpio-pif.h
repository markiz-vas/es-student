// gpio-pif.h // Интерфейс платформы по работе с выводами gpio
#pragma once

#include <stdbool.h>

typedef void (*gpio_pif_set_t)(void *context, bool value);
typedef bool (*gpio_pif_get_t)(void *context);

typedef struct {
    void *context;      // platform_gpio_t
    gpio_pif_set_t set; // Установить уровень (high) на выводе gpio по номеру пина
    gpio_pif_get_t get; // Считываем значение вывода gpio по номеру пина
} gpio_pif_t;
