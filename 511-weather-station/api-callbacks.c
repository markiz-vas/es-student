// заголовочный файл протокола команд
#include "api/api-commands.h"
// заголовочный файл чтобы из main.c можно было Инициализировать протокольный уровень драйвера экрана
#include "api-callbacks.h"
// содержит функции разбора команд для управления драйвером экрана ili9341
#include "api-parser/api-parser.h"
// Протокольный уровень интерфейса драйвера экрана ili9341
#include "middleware/middleware.h"
// подключение библиотека функций работы с дисплеем
#include "display/display.h"
// подключение библиотеки функций работы с геометрическими примитивами дисплея
#include "display/display-geometry.h"
// подключение библиотеки функций работы с текстовым выводом на дисплей
#include "display/display-text.h"

// заголовочный файл паспорта прошивки
#include "firmware.h" 

// стандартного ввода-вывода — тот же, что в любой программе на C
#include <stdio.h>


// Ссылка на структуру драйвера экрана ili9341
// middleware_t Содержит ili9341_driver_t ili9341 и display_mif_t display;
static const ili9341_driver_t *ili9341 = NULL;
static const display_mif_t    *display = NULL;

// Инициализация драйвера ili9341 для протокольного уровня
bool api_init(void *context) {
    // pif_t        *pif        = platform_init();
    // middleware_t *middleware = middleware_init(pif);
    // Инициализация протокольного уровня в main.c
    if (context == NULL) return false;

    // Приведение типа и получения адреса данных драйвера ili9341_driver_t ili9341
    const middleware_t *middleware = context;
    ili9341 = &middleware->ili9341;

    // Тестируем успешное подключение драйвера к нужному нам экрану ili9341
    if (!ili9341_bus_test(ili9341)) {
        return false;
    }

    // Указатель на интерфейс сохраняется после успешной проверки шины.
    // Ссылка на интерфейс работы с дисплеем
    display = &middleware->display;

    return true;
}

// Версия программы (название проекта, херня а не команда)
static void version_command(const command_t *command) {
    // Без аргументов
    if (command->argc != 0) {
        puts("ERR_ARGS");
        return;
    }

    puts("OK 431-display");
}

// Тестирование смены ориентации экрана ili9341
static void test_bus_command(const command_t *command) {
    // без аргументов
    if (command->argc != 0) {
        puts("ERR_ARGS");
        return;
    }

    // Тест смены ориентации провалися
    if (!ili9341_bus_test(ili9341)) {
        puts("ERR_DISPLAY");
        return;
    }

    // Вывод по заданию
    puts("OK MADCTL 0x48 0xA8 RESTORED");
}

// Чтение id устройства
static void read_id_command(const command_t *command) {
    // Без аргументов
    if (command->argc != 0) {
        puts("ERR_ARGS");
        return;
    }

    // сюда возвращается id устройства
    uint16_t id;

    // Чтение id
    if (!ili9341_read_id(ili9341, &id)) {
        puts("ERR_DISPLAY");    // ошибка чтения
        return;
    }

    // Вывод id устройства
    printf("OK ID 0x%04X\n", (unsigned)id);
}

// Команды вывода размера диспля
static void size_command(const command_t *command) {
    // Аргументов нет
    if (command->argc != 0) {
        puts("ERR_ARGS");
        return;
    }

    // Дисплей должен быть инициализирован
    if (display == NULL) {
        puts("ERR_DISPLAY");
        return;
    }

    // Вывод настройки дисплея (размеров)
    printf("OK %u %u\n", display->width, display->height);
}

// Включение подсветки
static void backlight_command(const command_t *command) {
    // Сюда читается значение
    bool enabled;

    // Допустимые значения 0-false и 1-true, иначе ошибка
    if (!api_parse_backlight(command, &enabled)) {
        puts("ERR_ARGS");
        return;
    }

    // Установить подсветку
    ili9341_set_backlight(ili9341, enabled);
    puts("OK");
}

// Очистить экран (заливка одним цветом, формат 0xFFFFFF)
static void screen_command(const command_t *command) {
    display_mif_color_t rgb;

    // Один обязательный аргумент
    // Преобразовать текст формата 0xFFFFFF в число u_int32.
    if (!api_parse_screen(command, &rgb)) {
        puts("ERR_ARGS");
        return;
    }

    // Есть Инициализация дисплея
    if (display == NULL) {
        puts("ERR_DISPLAY");
        return;
    }

    // Очистить экран (заливка одним цветом)
    if (!display_screen(display, rgb)) {
        puts("ERR_DISPLAY");
        return;
    }

    puts("OK");
}

// Отрисовать точку // Три аргумента x,y длиной до 5 символов и цвет формата 0xFFFFFF
static void pixel_command(const command_t *command) {
    uint16_t x, y;
    display_mif_color_t rgb;

    // Три аргумента x,y длиной до 5 символов и цвет формата 0xFFFFFF
    if (!api_parse_pixel(command, &x, &y, &rgb)) {
        puts("ERR_ARGS");
        return;
    }

    // Есть Инициализация дисплея
    if (display == NULL)     {
        puts("ERR_DISPLAY");
        return;
    }

    // Отрисовать точку
    if (!display_pixel(display, x, y, rgb)) {
        puts("ERR_DISPLAY");
        return;
    }

    puts("OK");

    /// ТЕОРИЯ /// п4.3.3 ///
    //  При неверных аргументах он отвечает ERR_ARGS. 
    //  Если запрос разобран, а контур нарисовать не удаётся, ответ будет ERR_DISPLAY.
}

// Отрисовать линию // Четыре аргумента x,y,x1,y1 длиной до 5 символов и цвет (tail) формата 0xFFFFFF
static void line_command(const command_t *command) {
    uint16_t x, y, x1, y1;
    display_mif_color_t rgb;

    // Четыре аргумента x,y,x1,y1 длиной до 5 символов и цвет (tail) формата 0xFFFFFF
    if (!api_parse_shape(command, &x, &y, &x1, &y1, &rgb)) {
        puts("ERR_ARGS");
        return;
    }

    // Есть Инициализация дисплея
    if (display == NULL) {
        puts("ERR_DISPLAY");
        return;
    }

    // Отрисовать линию
    if (!display_line(display, x, y, x1, y1, rgb)) {
        puts("ERR_DISPLAY");
        return;
    }

    puts("OK");
}

// Отрисовать прямоугольник (заливка) // Четыре аргумента x,y,a,b длиной до 5 символов и цвет (tail) формата 0xFFFFFF
static void fill_command(const command_t *command) {
    uint16_t x, y, width, height;
    display_mif_color_t rgb;

    // Четыре аргумента x,y,a,b длиной до 5 символов и цвет (tail) формата 0xFFFFFF
    if (!api_parse_shape(command, &x, &y, &width, &height, &rgb)) {
        puts("ERR_ARGS");
        return;
    }

    // Есть Инициализация дисплея
    if (display == NULL) {
        puts("ERR_DISPLAY");
        return;
    }

    // Отрисовать прямоугольник (заливка)
    if (!display_frect(display, x, y, width, height, rgb)) {
        puts("ERR_DISPLAY");
        return;
    }

    puts("OK");
}

// Отрисовать прямоугольник (контур) // Четыре аргумента x,y,a,b длиной до 5 символов и цвет (tail) формата 0xFFFFFF
static void rect_command(const command_t *command) {
    uint16_t x, y, width, height;
    display_mif_color_t rgb;

    // Четыре аргумента x,y,a,b длиной до 5 символов и цвет (tail) формата 0xFFFFFF
    if (!api_parse_shape(command, &x, &y, &width, &height, &rgb)) {
        puts("ERR_ARGS");
        return;
    }

    // Есть Инициализация дисплея
    if (display == NULL) {
        puts("ERR_DISPLAY");
        return;
    }

    // Отрисовать прямоугольник (контур)
    if (!display_rect(display, x, y, width, height, rgb)) {
        puts("ERR_DISPLAY");
        return;
    }

    puts("OK");
}

// Вывод текста // Обязательны 5 аргументов. x,y длиной до 5 символов; цвет текста fg и фона bg в формате 0xFFFFFF; текст (не пустой и в кавычках "")
static void text_command(const command_t *command) {
    uint16_t x, y;
    display_mif_color_t fg, bg;
    const char *text;

    // Обязательны 5 аргументов. x,y длиной до 5 символов; цвет текста fg и фона bg в формате 0xFFFFFF; текст (не пустой)
    if (!api_parse_text(command, &x, &y, &fg, &bg, &text)) {
        puts("ERR_ARGS");
        return;
    }

    // Есть Инициализация дисплея
    if (display == NULL) {
        puts("ERR_DISPLAY");
        return;
    }

    // Вывод текста
    if (!disp_text(display, x, y, fg, bg, text)) {
        puts("ERR_DISPLAY");
        return;
    }

    puts("OK");
}

// Печатаем информацию о приборе и проекте (info)
static void cmd_info(const command_t *command) {
    puts("");
    if (command) printf("Raspberry Pi Pico W, ILI9341, BME280:\n");
    // Печать
    printf("name: %s\n"   , FIRMWARE_NAME    );
    printf("version: %s\n", FIRMWARE_VERSION );
    printf("project: %s\n", FIRMWARE_PROJECT );
    printf("repo: %s\n"   , FIRMWARE_REPO    );
    printf("TASK: %s\n"   , TASK_INFO        );
    puts("");
}

// // ТЕСТОВАЯ функция //
// static void cmd_test(const command_t *command) {
//     screen_command(command);
// }

// Массив команд для декодирования COM-порта
const api_command_t api_commands[] = {
    // "имя команды"    , "описание команды (латиница!)", функция-обратный вызов},  // Описание команды (кирилица!)
    // {"test"          , "test <color>"                , cmd_test          },  // тест
    {"info"             , "device passport"             , cmd_info          },  // Паспорт устройства (информация о проекте)
    {"version"          , "show firmware name"          , version_command   },  // Версия программы (название проекта, херня а не команда) (без аргументов)
    {"disp_test_bus"    , "check SPI connection"        , test_bus_command  },  // Тестирование смены ориентации экрана ili9341 (без аргументов)
    {"disp_id"          , "read controller ID"          , read_id_command   },  // Чтение id устройства (без аргументов)
    {"disp_size"        , "show screen size"            , size_command      },  // Команды вывода размера диспля (width x height)
    {"disp_backlight"   , "<0|1>"                       , backlight_command },  // Включение подсветки (один аргумент) // Допустимые значения 0-false и 1-true, иначе ошибка
    {"disp_screen"      , "<color>"                     , screen_command    },  // Очистить экран (заливка одним цветом, формат 0xFFFFFF)
    {"disp_px"          , "<x> <y> <color>"             , pixel_command     },  // Отрисовать точку // Три аргумента x,y длиной до 5 символов и цвет формата 0xFFFFFF 
    {"disp_line"        , "<x0> <y0> <x1> <y1> <color>" , line_command      },  // Отрисовать линию // Четыре аргумента x,y,x1,y1 длиной до 5 символов и цвет (tail) формата 0xFFFFFF 
    {"disp_rect"        , "<x> <y> <w> <h> <color>"     , rect_command      },  // Отрисовать прямоугольник (заливка) // Четыре аргумента x,y,a,b длиной до 5 символов и цвет (tail) формата 0xFFFFFF 
    {"disp_frect"       , "<x> <y> <w> <h> <color>"     , fill_command      },  // Отрисовать прямоугольник (контур) // Четыре аргумента x,y,a,b длиной до 5 символов и цвет (tail) формата 0xFFFFFF 
    {"disp_text"        , "<x> <y> <fg> <bg> \"<text>\"", text_command      },  // Вывод текста // Обязательны 5 аргументов. x,y длиной до 5 символов; цвет текста fg и фона bg в формате 0xFFFFFF; текст (не пустой и в кавычках "")
};

// Общее количество команд (вычисляется и сохраняется в константу)
const uint32_t api_command_count = sizeof api_commands / sizeof api_commands[0];
