// api-callbacks.h // заголовочный файл чтобы из main.c можно было Инициализировать протокольный уровень драйвера экрана
#pragma once

#include <stdbool.h>

// Инициализация драйвера ili9341 для протокольного уровня
// Приведение void *context к типу middleware_t *middleware;
// middleware_t Содержит ili9341_driver_t ili9341 и display_mif_t display;
bool api_init(void *context);

// Функция для суперцикла, чтобы запустить телеметрию измерений
void tm_bme280_handle(void);

// Функция для суперцикла, чтобы выводить время и дату
void tm_datetime_handle(void);