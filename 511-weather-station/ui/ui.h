// ui.h // рисует три блока цвета на экране
#pragma once

#include "weather/weather.h"
#include "mif/display-mif.h"

/// п4.3.1 ///
// Тестовая заливка
bool ui_bands(const display_mif_t *display);
// Тестовая надпись
bool ui_es(const display_mif_t *display);


/// п5.1.1 ///

typedef struct {
    const display_mif_t *display;
    uint16_t clock_y;
} ui_t;

bool ui_init(ui_t *ui, const display_mif_t *display, const char *github_username);
bool ui_draw_measurements(const ui_t *ui, const weather_sample_t *sample);
bool ui_draw_clock(const ui_t *ui, const char *date, const char *time);
