#include "middleware.h"

// Создается структура и всем значения присваивается 0
static middleware_t middleware = {0};

// Инициализация протокольного уровня драйвера экрана + драйвер экрана
middleware_t *middleware_init(pif_t *pif) {
    // Инициализация драйвера
    ili9341_init(&middleware.ili9341, &middleware.display, &pif->spi, &pif->cs, &pif->dc,
                 &pif->reset, &pif->backlight, &pif->time);

    // Перезапуск restart драйвера через специальный регистр ()
    ili9341_start(&middleware.ili9341);

    return &middleware;
}
