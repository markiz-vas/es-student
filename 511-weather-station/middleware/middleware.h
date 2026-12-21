#pragma once

#include "interfaces/pif.h"
#include "ili9341/ili9341-driver.h"
#include "bme280-driver/bme280-driver-pif.h"

// Структура со всеми подключенными драйверами
typedef struct {
    ili9341_driver_t ili9341;
    display_mif_t display;
    bme280_driver_t bme280;
} middleware_t;

middleware_t *middleware_init(pif_t *pif,
                            bme280_time_us_fn time_us_fn,   // Функция времени (обязательно определяется вне драйвера)
                            bme280_log_fn     log_fn);      // Функция вывода лога (может быть NULL)
