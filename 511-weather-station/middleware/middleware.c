#include "middleware.h"

// Создается структура и всем значения присваивается 0
static middleware_t middleware = {0};

// Инициализация протокольного уровня драйвера экрана + драйвер экрана
middleware_t *middleware_init(pif_t *pif, bme280_time_us_fn time_us_fn,   // Функция времени (обязательно определяется вне драйвера)
                                          bme280_log_fn     log_fn)      // Функция вывода лога (может быть NULL)
{
    // Инициализация драйвера ili9341 
    ili9341_init(&middleware.ili9341, &middleware.display, &pif->spi, &pif->cs, &pif->dc,
                 &pif->reset, &pif->backlight, &pif->time);

    // Перезапуск restart драйвера через специальный регистр ()
    ili9341_start(&middleware.ili9341);

    // Инициализация драйвера bme280
    bme280_init_pif(&middleware.bme280, &pif->i2c, time_us_fn, log_fn);

    // Запуск датчика по умолчанию
    bme280_driver_init(&middleware.bme280, pif->i2c.address);

    return &middleware;
}
