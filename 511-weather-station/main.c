// заголовочный файл протокола api
#include "api/api.h"
// заголовочный файл для функций обратного вызова дисплея ili9341
#include "api-callbacks.h"
// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"
// заголовочный файл протокольного уровня
#include "middleware/middleware.h"
// Тестовая проверка работоспособности дисплея
#include "ui/ui.h"

// стандартного ввода-вывода — тот же, что в любой программе на C
#include <stdio.h>




int main(void) {
    // подготовить стандартный ввод-вывод по каналам, включённым в CMake
    // pico_enable_stdio_usb (${PROJECT_NAME} 1) // CMakeLists.txt
    // pico_enable_stdio_uart(${PROJECT_NAME} 0) // CMakeLists.txt
    // запускает стандартный ввод-вывод и настраивает выводы (теперь только здесь) // platform.h //
    // platform_init();

    // ТЕОРИЯ //
    // Обратите внимание, что канал включается целиком, в обе стороны сразу:
    // отдельно настраивать приём не нужно. Забыть можно любую из двух строк,
    // и обе ошибки выглядят одинаково неприятно — проект собирается, плата работает,
    // светодиод мигает, а терминал молчит.
    // Никакого сообщения об ошибке при этом не будет: сборке нечего сообщать,
    // ведь и print_f() на месте, и канал формально существует,
    // просто он не попал в образ или не был включён.

    // По умолчанию подключаемся к датчику bme280 по адресу 0x76
    uint8_t address_bme280 = 0x76;

    // ссылка на протоколы pif и mif + создание объектов (экземпляров драйверов)
    pif_t        *pif        = platform_init(address_bme280);
    middleware_t *middleware = middleware_init(pif, platform_time_us, platform_bme_log);

    // // Передать функцию обратного вызова для вывода лога
    // bme280_set_log(&middleware->bme280, platform_bme_log);

    /// ТЕОРИЯ /// п4.3.1 ///
    //  Платформа настраивает SPI0 в режиме 0 с частотой 10 МГц, 
    //  выставляет начальные уровни CS, D/C, RESET и LED и возвращает pif_t. 
    //  middleware_init передаёт операции платформы драйверу и вызывает ili9341_start. 
    //  В этом задании запуск выполняет аппаратный сброс.
    /// ТЕОРИЯ /// п4.3.1 ///
    //  В main.c операции платформы передаются в middleware_init, 
    //  а полученный объект — в api_init. 
    //  После запуска программа принимает команды в цикле. 
    //  В api-parser/ разбираются аргументы команд, 
    //  а в api-callbacks.c находятся обработчики диагностики и подсветки.

    // Рисуем полосы на экране
    ui_bands(&middleware->display);
    // Рисуем тестовую надпись
    ui_es(&middleware->display);
    /// ТЕОРИЯ /// п4.3.1 ///
    // После вывода полос api_init получает тот же объект внутри middleware.

    // Передаём в api-calbacks ссылки на экземпляры устройств
    api_init(middleware); 
    
    // text-protocol //
    // Инициализация протокола через usb
    stdio_text_protocol_init();

    // Включить светодиод 1 (true - датчик BME280 подключен)
    // Индикация _init и ready
    platform_led_set(middleware->bme280.sensor._init && middleware->bme280.sensor.ready);

    // Создаем пустую структуру
    ui_t screen = {0};
    // Инициализация (отрисовка) окна на дисплее
    ui_init(&screen, &middleware->display, "markiz-vas");

    // Инициализация метеостанции (1000 ms)
    weather_init(&screen, &middleware->bme280, &pif->time, 1000);



    // Бесконечный цикл (Суперцикл) - это обязательное условие,
    // Так как все программы запускаются на Земле 1 раз
    while (1)
    {
        // Флаг переполнения аргументов
        bool invalid_quotes;

        // Считываем строку на вход
        // const command_t *command = stdio_text_protocol_handle();             // раньше было так
        // const command_t *command = stdio_text_protocol_handle_with_tail();   // а ещё было так :)
        const command_t *command = stdio_text_protocol_handle_quoted(&invalid_quotes);

        // принятая строка становится командой, команда — действием прибора
        if (command != NULL) {
            // Обработка команды в api.h
            api_handle(command);
        } else if (invalid_quotes) {
            puts("ERR_ARGS");   // Если слишком много аргументов - вернуть ошибку
        }
        //if (command == NULL) continue;

        // Функция для суперцикла, чтобы запустить измерения датчика на экране
        weather_handle();

        // Функция для суперцикла, чтобы выводить время и дату
        tm_datetime_handle();
        
        // Функция для суперцикла, чтобы запустить телеметрию измерений
        tm_bme280_handle();
    }// Суперцикл
}
