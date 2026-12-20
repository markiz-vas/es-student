// api-parser.h // содержит функции разбора команд для управления драйвером экрана ili9341
#pragma once

/// п4.3.1 ///
// Подключение протокольного интерфейса
#include "mif/display-mif.h"
// Подключение текстового протокола
#include "stdio-text-protocol/stdio-text-protocol.h"

/// п5.1.1 ///
// Подключение часов
#include "clock/clock.h"



/// п4.3.1 ///
// Возвращает bool значение из принятой команды для включения подсветки экрана
bool api_parse_backlight(const command_t *command, bool *enabled);
// Возвращает rgb значения для заливки экрана
bool api_parse_screen(const command_t *command, display_mif_color_t *rgb);
// Возвращает координаты точки и её цвет
bool api_parse_pixel(const command_t *command, uint16_t *x, uint16_t *y, display_mif_color_t *rgb);
// Возвращает координаты прямоугольника и его цвет (для заливки)
bool api_parse_shape(const command_t *command, uint16_t *x, uint16_t *y, uint16_t *a, uint16_t *b, display_mif_color_t *rgb);
// Возвращает координаты начала текста и его цвет и заливку, а так же сам "текст"
bool api_parse_text(const command_t *command, uint16_t *x, uint16_t *y, display_mif_color_t *fg, display_mif_color_t *bg, const char **text);

/// п5.1.1 ///
// Возвращает информацию о дате и времени в структуру clock_datetime_t datetime
bool api_parse_datetime(const command_t *command, clock_datetime_t *datetime);