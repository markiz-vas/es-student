#include "ui/ui.h"
#include "display/display-geometry.h"

#include <stddef.h>

bool ui_bands(const display_mif_t *display) {
    if (display == NULL)
        return false;

    // Ширина каждой из первых двух полос равна трети ширины экрана. Последняя занимает все оставшиеся столбцы.
    uint16_t band = display->width / 3;

    // // Нарисовать три полосы цвета (напрямую)
    // display->fill(display->context, 0, 0, band, display->height, 0xFF0000);
    // display->fill(display->context, band, 0, band, display->height, 0x00FF00);
    // display->fill(display->context, 2 * band, 0, display->width - 2 * band, display->height, 0x0000FF);

    // Нарисовать три полосы цвета (через интерфейс фигур)
    display_frect(display, 0, 0, band, display->height, 0xFF0000);
    display_frect(display, band, 0, band, display->height, 0x00FF00);
    display_frect(display, 2 * band, 0, display->width - 2 * band, display->height, 0x0000FF);

    return true;
}
