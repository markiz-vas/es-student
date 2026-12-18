#include "display/display-geometry.h"
#include "display/display.h"

#include <stdlib.h>

// Рисует область (прямоугольник), заливает его цветом
bool display_frect(const display_mif_t *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, display_mif_color_t color) {
    // Вызовите display_contains(display, x, y, width, height), 
    //  чтобы проверить всю область до первой записи. Верните false, если проверка не прошла.
    // Вызовите display->fill с контекстом, координатами, размерами и цветом и верните результат операции.

    // Проверка границ заливки
    if (!display_contains(display, x, y, width, height))
        return false;

    // Заливка области одним цветом
    return display->fill(display->context, x, y, width, height, color);

    // ili9341_driver_t display->context
}

// Рисует точку заданного цвета
bool display_pixel(const display_mif_t *display, uint16_t x, uint16_t y, display_mif_color_t color) {
    return display_frect(display, x, y, 1, 1, color);
}

// Рисует линию заданного цвета
bool display_line(const display_mif_t *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, display_mif_color_t color) {
    // Точка занимает одну ячейку. После проверки концов алгоритм отрезка выбирает, 
    // когда продвинуть точку по X и по Y. Отрезок включает обе конечные точки.

    if (!display_contains(display, x0, y0, 1, 1) || !display_contains(display, x1, y1, 1, 1))
        return false;

    int32_t x = x0, y = y0;
    int32_t dx = labs((int32_t)x1 - x0), dy = -labs((int32_t)y1 - y0);
    int32_t step_x = x0 < x1 ? 1 : -1;
    int32_t step_y = y0 < y1 ? 1 : -1;
    int32_t error = dx + dy;

    // Рисуем линию по точкам
    while (1) {
        if (!display_pixel(display, (uint16_t)x, (uint16_t)y, color)) return false;
        if (x == x1 && y == y1) return true;
        int32_t twice = 2 * error;
        if (twice >= dy) {
            error += dy;
            x += step_x;
        }
        if (twice <= dx) {
            error += dx;
            y += step_y;
        }
    }
}

// Рисует контуры прямоугольника заданным цветом
bool display_rect(const display_mif_t *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, display_mif_color_t color) {
    // Контур состоит из двух горизонтальных и двух вертикальных заливок шириной в одну точку. 
    // У прямоугольника высотой или шириной в одну точку достаточно одной заливки. 
    // В вертикальных сторонах углы исключены, потому что их уже нарисовали горизонтальные.
    
    // Проверка границ контура
    if (!display_contains(display, x, y, width, height))
        return false;

    // Рисуем точку
    if (width == 1 || height == 1)
        return display_frect(display, x, y, width, height, color);

    uint16_t right = x + width - 1;
    uint16_t bottom = y + height - 1;

    // Верхняя линия
    if (!display_frect(display, x, y, width, 1, color))
        return false;
    // Левая линия
    if (!display_frect(display, x, bottom, width, 1, color))
        return false;

    if (height == 2)
        return true;

    uint16_t side_y = y + 1;
    uint16_t side_height = height - 2;

    // Нижняя линия
    if (!display_frect(display, x, side_y, 1, side_height, color))
        return false;

    // Правая линия
    return display_frect(display, right, side_y, 1, side_height, color);
}
