// ui.h // рисует три блока цвета на экране + функции экрана метеостанции
#pragma once

#include "weather/weather.h"
#include "mif/display-mif.h"

/// п4.3.1 ///
// Тестовая заливка
bool ui_bands(const display_mif_t *display);
// Тестовая надпись
bool ui_es(const display_mif_t *display);


/// п5.1.1 ///

// Структура с дисплеем
typedef struct {
    const display_mif_t *display;   // Интерфейс дисплея (функции отрисовки на дисплее)
    uint16_t clock_y;               // Часы 12 или 24 формат
} ui_t;

// Начальная загрузка экрана метеостанции
bool ui_init(ui_t *ui, const display_mif_t *display, const char *github_username);

// Функция вывода данных о полученных характеристиках
bool ui_draw_measurements(const ui_t *ui, const weather_sample_t *sample);

// Функция вывода часов
bool ui_draw_clock(const ui_t *ui, const char *date, const char *time);
