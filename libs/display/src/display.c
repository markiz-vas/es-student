#include "display/display.h"

// Проверка корректности размеров экрана
bool display_contains(const display_mif_t *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height) {
    return width != 0 && height != 0 &&
           (uint32_t)x + width <= display->width &&
           (uint32_t)y + height <= display->height;
}

// Очистить экран (заливка одним цветом)
bool display_screen(const display_mif_t *display, display_mif_color_t color) {
    return display->fill(display->context, 0, 0, display->width, display->height, color);
}
