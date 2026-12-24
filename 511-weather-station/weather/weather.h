// weather.h // Интерфейс модуля метеостанции. Обращается к драйверам датчика bme280 и экрана ILI9341
#pragma once

#include <stdbool.h>    // ради типа bool
#include <stddef.h>     // для работы с памятью и базовыми типами данных (NULL, size_t)
#include <stdint.h>     // ради типа uintptr_t, uint32_t, uint16_t, uint8_t

// Структура с результатами вычисления датчика BME280
typedef struct {
    int32_t temperature_deci_c; // градусы цельсия
    uint32_t pressure_mm_hg;    // мм ртутного столба
    uint32_t humidity_deci_pct; // влажность в процентах
} weather_sample_t;


// Инициализация драйвера BME280 по адресу address
uint8_t w_datchik_init(void *driver, uint8_t address);