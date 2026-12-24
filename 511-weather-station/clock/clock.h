// clock.h // Моддуль часов, время хранит в секундах
#pragma once

#include "pif/time-pif.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Структура для хранения информации о дате и времени
typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t weekday;
} clock_datetime_t;

// Инициализация времени (ссылка на структуру)
void clock_init(const time_pif_t *time);

// Установить дату и время (возврат успех)
bool clock_set(const clock_datetime_t *datetime);

// Возврат текущей даты и времени (возврат успех)
bool clock_get(clock_datetime_t *datetime);

// Преобразование даты и времени в текстовые переменные date and time
void clock_format(const clock_datetime_t *datetime, char *date, size_t date_size, char *time, size_t time_size);
