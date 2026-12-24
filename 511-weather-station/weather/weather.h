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

/// W_DATCHIK /// BEGIN ///
/// Фунфкции для обхода проверок (можно было бы обойтись и без них) ///
// Инициализация драйвера BME280 по адресу address
uint8_t w_datchik_init(void *driver, uint8_t address);
// Проверка Датчика BME280 на работоспособность
bool w_datchik_bus_test(void *driver);
// Проверить ID. Требует успешной init, сохраняет ready.
uint8_t w_datchik_check_id(void *sensor);
// Запустить одно новое измерение и применить коэффициенты экземпляра в значениях цельсия, паскаля и влажности
uint8_t w_datchik_measure(void *sensor, void *out);
// Запустить одно новое измерение и применить коэффициенты экземпляра в значениях уровня на выходе
uint8_t w_datchik_measure_raw(void *sensor, void *out);
// Прочитать регистр в буфер заданной длины
uint8_t w_datchik_read_reg(void *sensor, uint8_t reg, uint8_t *buffer, size_t length);
// Записать в регистр буфер заданной длины
uint8_t w_datchik_write_reg(void *sensor, uint8_t reg, uint8_t value);
/// W_DATCHIK /// END ///


/// WEATHER /// BEGIN ///
// Функция инициализации экрана (ui_t), датчика (bme280_driver_t) и функции времени (time_pif_t)
// step_ms - шаг измерений и вывода на экран значений времени (если оно задано)
bool weather_init(void *ui, void *bme_sensor, void *pif_time, uint32_t period_ms);

// Функция для суперцикла, чтобы запустить измерения датчика на экране
void weather_handle(void);

// Возвращает структуру с последними измерениями
weather_sample_t get_weather_measure(void);

// 

/// WEATHER /// END ///
    
