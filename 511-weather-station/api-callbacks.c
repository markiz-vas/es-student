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
// ради функции isdigit()
#include <ctype.h>
// ради errno и ERANGE
#include <errno.h>
// ради strtoul
#include <stdlib.h>
// для работы со строками, strcmp() и memset()
#include <string.h>
// Для печати uint32_t через макрос PRIu32
#include <inttypes.h>

// Временное подключение датчика через platform.h
// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"

// weather.h // Интерфейс модуля метеостанции. Обращается к драйверам датчика bme280 и экрана ILI9341
#include "weather/weather.h"


// Ссылка на структуру драйвера экрана ili9341
// middleware_t Содержит ili9341_driver_t ili9341 и display_mif_t display;
static const ili9341_driver_t *ili9341 = NULL;
static const display_mif_t    *display = NULL;
static       bme280_driver_t  *bme280  = NULL;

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

    // Приведение типа и получения адреса данных драйвера bme280_driver_t bme280
    middleware_t *middleware2 = context;
    bme280 = &middleware2->bme280;

    // Тестируем успешное подключение драйвера к нужному нам датчику bme280
    if (!w_datchik_bus_test(bme280)) {
        return false;
    }


    return true;
}









// Переменные для телеметрии датчика давления
static uint32_t period_bme_ms = 0;  // Период опроса   (мс, милисекунды, 10-3)
static uint64_t next_bme_poll_us;   // Следующий опрос (мкс, микросекунды, 10-6)
static bool telemetry_needs_init_bme = true; // Флаг необходимости инициализации датчика

// Переводит статус в текст
static const char *status_name(bme280_status_t status) {
    static const char *const names[] = {
        [BME280_OK]             = "BME280_OK",
        [BME280_BAD_ARGUMENT]   = "BME280_BAD_ARGUMENT",
        [BME280_IO_ERROR]       = "BME280_IO_ERROR",
        [BME280_WRONG_DEVICE]   = "BME280_WRONG_DEVICE",
        [BME280_TIMEOUT]        = "BME280_TIMEOUT",
        [BME280_UNIMPLEMENTED]  = "BME280_UNIMPLEMENTED",
        [BME280_NOT_INITIALIZED]= "BME280_NOT_INITIALIZED",
    };
    return names[status];

    /// ТЕОРИЯ ///
    // В status_name() каждый элемент массива стоит на месте своего статуса, 
    //  поэтому порядок строк не зависит от порядка в перечислении.
}


// Переменные для телеметрии вывода времени
static uint32_t period_time_ms = 0;  // Период опроса   (мс, милисекунды, 10-3)
static uint64_t next_time_poll_us;   // Следующий опрос (мкс, микросекунды, 10-6)

// Результат операции часов. 
enum time_status {
    // Операция выполнена успешно.
    TIME_OK,
    // Некорректные аргументы или настройки не готовы для измерения.
    TIME_BAD_ARGUMENT,
    // Инициализация ещё не выполнялась или последняя попытка не удалась.
    TIME_NOT_INITIALIZED
};
// Результат операции драйвера. 
typedef enum time_status time_status_t;

// Переводит статус в текст
static const char *status_name_time(time_status_t status) {
    static const char *const names[] = {
        [TIME_OK]               = "TIME_OK",
        [TIME_BAD_ARGUMENT]     = "TIME_BAD_ARGUMENT",
        [TIME_NOT_INITIALIZED]  = "TIME_NOT_INITIALIZED",
    };
    return names[status];
}
// Статус инициализации часов (задается в функции time_set)
time_status_t datetime_status = TIME_NOT_INITIALIZED;





// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.
static bool parse_u32(const char *text, uint32_t *value) {
    // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
    if (!isdigit((unsigned char)text[0])) return false;

    char *end;  // Сюда возвращается символ после числа
    errno = 0;  // #include <errno.h> // Если число не поместилось в тип
    unsigned long number = strtoul(text, &end, 10); // #include <stdlib.h> // Перевод в число

    // после числа остались символы или число не поместилось
    if (*end != '\0' || errno == ERANGE || number > UINT32_MAX) return false;

    // Приведение к типу число и возврат его
    *value = (uint32_t)number;
    // Это число, всё хорошо
    return true;

    /// ТЕОРИЯ ///
    // Запись числа обработчик принимает при трёх условиях:
    //      запись начинается с цифры;
    //      после цифр в строке ничего нет;
    //      число помещается в uint32_t.

    // Если хотя бы одно условие нарушено, прибор отвечает отказом с подсказкой и период не меняет. 
    // Так должны заканчиваться led_period без аргумента, led_period 5x, led_period -1 и led_period 99999999999.

    // Число из строки читает стандартная функция strtoul(). 
    //  Через второй параметр она сообщает, где кончилось число, 
    //  поэтому второе условие проверить легко. 
    //  Первое и третье она не проверяет. 
    //  Знак минус strtoul() принимает и обращает результат по правилам беззнакового типа: 
    //  из -1 получится 4294967295, и прибор согласится мигать с периодом почти в 50 суток. 
    //  Число, которое не поместилось в тип, она заменяет наибольшим значением 
    //  и сообщает об этом через переменную errno. 
    //  Обе проверки приходится делать самим.
}

// Можно ли перевести текст в десятичное число (результат в value)
static bool read_decimal(const char *text, uint32_t max, uint32_t *value) {
    // Число не должно начинаться с "+" или "-"
    if (*text == '+' || *text == '-') return false;

    char *end;  // Сюда возвращается символ после числа
    errno = 0;  // #include <errno.h> // Если число не поместилось в тип

    // #include <stdlib.h> // Перевод в число
    unsigned long result = strtoul(text, &end, 10);
    // после числа остались символы или число не поместилось (больше max)
    if (end == text || *end != '\0' || errno == ERANGE || result > max) return false;

    // Приведение к типу число и возврат его
    *value = (uint32_t)result;
    // Это число, всё хорошо
    return true;

    /// ТЕОРИЯ ///
    //  strtoul() принимает минус и молча превращает отрицательное число в большое положительное, поэтому знак проверяют заранее. 
    //  end показывает, где закончилось число. 
    //  Если за ним остались символы или число не поместилось в unsigned long, аргумент не принимается. 
}

/// TASK 4.1.1 /// i2c /// BEGIN ///
// Перевод символа из 16-ричного числа в 10-е 
static int hex_digit(char c) {
    // Переводим символ из 16-ричного числа (char) в 10-е (int)
    if (c >= '0' && c <= '9') return c - '0';       // Проверка и перевод
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;  // Проверка и перевод
    return -1;  // Символ не является 16-ричное число
}

// Разбор строки (text) и перевод из 16-ричного числа формата "0xFF" в 10-е [0..255]
static bool read_byte(const char *text, uint8_t *byte) {
    // Проверка на корректность ссылок
    if (text == NULL) return false; // ошибка
    if (byte == NULL) return false; // ошибка

    // Проверка формата строки
    if (strlen(text) != 4 || text[0] != '0' || text[1] != 'x') {
        return false; // ошибка
    }

    // Перевод 3 и 4 символов строки text в десятиричное число
    int high = hex_digit(text[2]);
    int low  = hex_digit(text[3]);
    // Проверка на корректность перевода
    if (high < 0 || low < 0) return false; // ошибка

    // Собираем десятиричное число [0..255]
    *byte = (uint8_t)(high * 16 + low);
    return true; // успех
}

// Переводим поданных текс (text) адреса в 10-е число [0..255], которое записываем в address
static bool read_address(const char *text, uint8_t *address) {
    // Проверка на корректность ссылок
    if (text    == NULL) return false; // ошибка
    if (address == NULL) return false; // ошибка

    // Адреса от 0x08 до 0x77 доступны для обычных устройств. 
    // Остальные значения зарезервированы
    return read_byte(text, address) && *address >= 0x76 && *address <= 0x77;
}
/// TASK 4.1.1 /// i2c /// END ///


/// TASK 4.2.1 /// bme-read /// BEGIN ///
// Инициализация датчика BME280 по протоколу i2c и адресу [address], по умолчанию 0x76
static void bme_init(const command_t *command) {
    // без аргументов взять адрес из bus.address: после запуска там 0x76,
    // а после команды с явным адресом — последний сохранённый адрес
    // при одном аргументе разобрать его через read_byte() и проверить, что это 0x76 или 0x77
    // если аргументов больше одного, разбор не удался или указан другой адрес,
    // напечатать BME280_BAD_ARGUMENT и выйти
    // сохранить адрес в bus.address
    // вызвать bme280_init() и напечатать имя статуса

    // Статус результата
    bme280_status_t status = BME280_BAD_ARGUMENT;

    // Если аргументов больше одного - ошибка
    if (command->argc > 1) {
        printf("%s\n", status_name(status));
        // platform_led_2_set(false);
        return; // ошибка
    } 

    // Значение нового адреса
    uint8_t address_new = bme280->i2c->address;

    // Если нет аргументов (argc == 1), то адрес bus.address = 0x76
    // Если есть аргумент [address], то после его проверки bus.address = read_address()
    if (command->argc == 1) {
        // Значения адреса
        uint8_t address = 0;
        // Проверка на корректность значения адреса [0x76 или 0x77]
        if (!read_address(command->argv[0], &address)) {
            printf("%s\n", status_name(status));
            // platform_led_2_set(false);
            return; // ошибка
        }
        // Сохраняем адрес
        address_new = address;
    } 

    // test
    //printf("bme: addr 0x%02X\n", bus.address);

    // Инициализация драйвера i2c для BME280
    // status = bme280_driver_init(bme280, address_new);
    status = w_datchik_init(bme280, address_new);

    // Индикация _init и ready
    platform_led_set(bme280->sensor._init && bme280->sensor.ready);

    // Вывод статуса
    printf("%s\n", status_name(status));

    // Если статус неудача, то на следующем опросе телеметрии инициализация датчика
    telemetry_needs_init_bme = status != BME280_OK;
}


static void bme_id(const command_t *command) {
    // без аргументов напечатать статус bme280_check_id(), иначе BME280_BAD_ARGUMENT

    // Статус результата
    bme280_status_t status = BME280_BAD_ARGUMENT;

    // Если нет аргументов
    if (command->argc == 0) {
        // Проверка id
        status = w_datchik_check_id(&bme280->sensor);


        // Индикация _init и ready
        platform_led_set(bme280->sensor._init && bme280->sensor.ready);
    }


    // Вывод статуса
    printf("%s\n", status_name(status));
}

static void read_regs(const command_t *command) {
    // разобрать номер регистра через read_byte(), число байтов length через read_decimal()
    // с пределом 256 - reg, нулевое число байтов не принимать
    // вызвать bme280_read_reg(&sensor, reg, buffer, length) и напечатать имя статуса без перевода строки
    // при BME280_OK напечатать каждый байт через " 0x%02X"

    // Максимальное количество байт в буфере
    #define MAX_BUFFER 256

    // Статус результата
    bme280_status_t status = BME280_BAD_ARGUMENT;

    // Обязательные аргументы <register> <count> 
    uint8_t  reg   = 0; // Номер первого регистра BME280.
    uint32_t count = 0; // count Число байтов для чтения, от 1 до (0x100 - reg)

    // Если аргументов не равно 2
    if (command->argc != 2) {
        printf("%s\n", status_name(status));
        return; // ошибка
    } 

    // Читаем номер регистра
    if (!read_byte(command->argv[0], &reg)) {
        printf("%s\n", status_name(status));
        return; // ошибка
    }

    // Читаем количество байт (если не число или count == 0  --  то ошибка)
    if (!read_decimal(command->argv[1], MAX_BUFFER-reg, &count) || count == 0) {
        printf("%s\n", status_name(status));
        return; // ошибка
    }

    // Буфер обмена
    uint8_t buffer[MAX_BUFFER];

    // Чтение значений в буфер
    status = w_datchik_read_reg(&bme280->sensor, reg, buffer, count);

    // Индикация _init и ready
    platform_led_set(bme280->sensor._init && bme280->sensor.ready);

    // Печать статуса (без перевода строки)
    printf("%s", status_name(status));

    // Если буфер заполнен, то напечатать каждый байт через " 0x%02X"
    if (status == BME280_OK) {
        // Цикл по буферу
        for (uint8_t i = 0; i < count; i++) 
            printf(" 0x%02X", buffer[i]);
    }//BME280_OK

    // Печать перевод строки
    puts("");
}
/// TASK 4.2.1 /// bme-read /// END ///


/// TASK 4.2.2 /// bme-write /// BEGIN ///
// Записать один байт <value> в регистр <register>
static void write_reg(const command_t *command) {
    // принять ровно два аргумента — номер регистра и значение
    // разобрать оба через read_byte(), при ошибке напечатать BME280_BAD_ARGUMENT и выйти
    // напечатать имя статуса bme280_write_reg()

    // Статус результата
    bme280_status_t status = BME280_BAD_ARGUMENT;

    // Обязательные аргументы <register> <value> 
    uint8_t reg   = 0; // Номер первого регистра BME280.
    uint8_t value = 0; // Значение, записываемое в регист

    // Если аргументов не равно 2
    if (command->argc != 2) {
        printf("%s\n", status_name(status));
        return; // ошибка
    } 

    // Читаем номер регистра
    if (!read_byte(command->argv[0], &reg)) {
        printf("%s\n", status_name(status));
        return; // ошибка
    }

    // Читаем значение value
    if (!read_byte(command->argv[1], &value)) {
        printf("%s\n", status_name(status));
        return; // ошибка
    }

    // Чтение значений в буфер
    status = w_datchik_write_reg(&bme280->sensor, reg, value);

    // Индикация _init и ready
    platform_led_set(bme280->sensor._init && bme280->sensor.ready);

    // Печать статуса
    printf("%s\n", status_name(status));
}

// Измеряет температура, давление, влажность в кодах АЦП
static void bme_raw(const command_t *command) {
    // без аргументов вызвать bme280_measure_raw(), иначе BME280_BAD_ARGUMENT
    // напечатать имя статуса, при BME280_OK три отсчёта через пробел
    // в порядке температура, давление, влажность
    
    // Структура с данными
    bme280_raw_t raw;

    // Статус результата
    bme280_status_t status = BME280_BAD_ARGUMENT;

    // Если нет аргументов
    if (command->argc == 0) {
        // Измерение в кодах АЦП
        status = w_datchik_measure_raw(&bme280->sensor, &raw);

        // Индикация _init и ready
        platform_led_set(bme280->sensor._init && bme280->sensor.ready);
    }

    // Вывод статуса (без перевода строки)
    printf("%s", status_name(status));

    // Проверка на корректные значения
    if (status == BME280_OK) {
        // температура, давление, влажность
        printf(" %" PRIu32, raw.temperature );
        printf(" %" PRIu32, raw.pressure    );
        printf(" %" PRIu16, raw.humidity    );
    }//BME280_OK

    // Печать перевод строки
    puts("");
}
/// TASK 4.2.2 /// bme-write /// END ///


/// TASK 4.2.3 /// bme-measure /// END ///
// Печать строки с результатами измерения в привычных нам значениях
static void print_sample(bme280_status_t status, const bme280_sample_t *sample) {
    // Печать статуса (без перевода)
    printf("%s", status_name(status));

    // Проверка на корректные значения
    if (status == BME280_OK) {
        // Получаем значение температуры
        int32_t t = sample->temperature_centi_c;
        uint32_t magnitude = (uint32_t)(t < 0 ? -(int64_t)t : t);
        // Получаем значение давления
        uint32_t p = sample->pressure_pa;
        // Получаем значение влажности
        uint32_t h = sample->humidity_milli_pct;

        // Печать показателей
        printf(" %s%" PRIu32 ".%02" PRIu32 " °C, %" PRIu32 " Pa, %" PRIu32 ".%03" PRIu32 " %%RH",
               t < 0 ? "-" : "", magnitude / 100, magnitude % 100, p, h / 1000, h % 1000);

        /// ТЕОРИЯ п4.2.3 ///
        //  Знак температуры печатается отдельно, а делится модуль значения. 
        //  Иначе при температуре от −1 до 0 °C целая часть станет нулём и минус потеряется.
    }

    // Печать перевод строки
    puts("");
}

// Измеряет температура, давление, влажность в Цельсиях, Паскалях, % влажности
static void measure_old(const command_t *command) {
    // без аргументов вызвать bme280_measure(), иначе BME280_BAD_ARGUMENT
    // напечатать результат через print_sample()

    // Структура с данными
    bme280_sample_t sample;

    // Статус результата
    bme280_status_t status = BME280_BAD_ARGUMENT;

    // Флаг разрешающий замеры (При NULL - замеры разрешены)
    bool flag = true;
    // Проверка на отсутствие аргументов (argc > 1) - запрет вычислений
    if (command) if (command->argc != 0) flag = false;

    // Если нет аргументов
    // if (command->argc == 1) {
    if (flag) {
        // Измерение в кодах АЦП
        status = w_datchik_measure(&bme280->sensor, &sample);

        // Индикация _init и ready
        platform_led_set(bme280->sensor._init && bme280->sensor.ready);
    }

    // Печать результата
    print_sample(status, &sample);

    // Должна быть следующая печать
    // "OK 27.3 C, 747 mm Hg, 24.5 %RH"
    // Температура должна быть от −40 до 85 °C, давление от 600 до 850 мм рт. ст., влажность от 0 до 100 %.
}
/// TASK 4.2.3 /// bme-measure /// END ///


/// TASK 4.2.4 /// bme-tm /// BEGIN ///
// Запуск телеметрии датчика BME280 <period_ms> (мс, милисекунды, 10-3)
static void bme_tm(const command_t *command) {
    // Статус результата
    bme280_status_t status = BME280_BAD_ARGUMENT;

    // Аргумент <period_ms> обязателен
    if (command->argc != 1) {
        printf("%s\n", status_name(status)); // Печать статуса
        return; //ранний выход с ошибкой
    }

    // Промежуточное значение периода
    uint32_t requested;   // Сюда возвращается число
    // Проверка на число и перевод строки в число
    bool isNumber = parse_u32(command->argv[0], &requested);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // Сохраняем период
        period_bme_ms = requested;
        // Вычисляем следующее время обработки
        next_bme_poll_us = platform_time_us(NULL) + (uint64_t)period_bme_ms * 1000;
        // Статус операции
        status = BME280_OK;
    }

    // Печать статуса
    printf("%s\n", status_name(status));

    /// ТЕОРИЯ /// п4.2.4 ///
    // Нулевой период при запуске выключает опрос. 
    //  Первый опрос назначается через один период от момента команды. 
    //  Период приводится к 64-битному типу до умножения, 
    //  иначе при большом периоде перевод в микросекунды переполнит uint32_t. 
    //  platform_time_us() не использует interface, поэтому ей можно передать NULL
}

// Функция для суперцикла, чтобы запустить телеметрию измерений
void tm_bme280_handle(void) {
    // при нулевом периоде вернуться
    if (period_bme_ms == 0) return;


    // Вычисление монотонного времени
    uint64_t now = platform_time_us(NULL);
    // если срок next_poll_us не наступил, вернуться
    if (now < next_bme_poll_us) return;

    // Вычисляем следующее время обработки
    next_bme_poll_us = now + (uint64_t)period_bme_ms * 1000;
    
    // Статус результата
    bme280_status_t status = BME280_OK;
    // Необходимо Инициализировать датчик?
    if (telemetry_needs_init_bme)
        //status = bme280_driver_init(bme280, bme280->i2c->address);
        status = w_datchik_init(bme280, bme280->i2c->address);
    
    // Структура с данными
    bme280_sample_t sample;
    // Опрос датчика (получение результатов)
    if (status == BME280_OK)
        status = w_datchik_measure(&bme280->sensor, &sample);

    // Если статус неудача, то на следующем опросе телеметрии инициализация датчика
    telemetry_needs_init_bme = status != BME280_OK;

    // Вывод
    printf("TM ");
    print_sample(status, &sample);

    // Индикация _init и ready
    platform_led_set(bme280->sensor._init && bme280->sensor.ready);

    /// ТЕОРИЯ /// п4.2.4 ///
    //  Следующий срок назначается от текущего времени до обращения к датчику. 
    //  Длительность измерения входит в период, и строки идут через заданный интервал. 
    //  Вызовы драйвера блокируют суперцикл на время измерения, около 10 мс, 
    //  поэтому команды между строками обрабатываются почти без задержки.
}
/// TASK 4.2.4 /// bme-tm /// END ///



/// TASK 4.3.1 /// bme-display /// BEGIN ///
// Версия программы (название проекта, херня а не команда)
static void version_command(const command_t *command) {
    // Без аргументов
    if (command->argc != 0) {
        puts("ERR_ARGS");
        return;
    }

    puts("OK 511-weather-station");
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

/// TASK 4.3.1 /// bme-display /// END ///


/// TASK 5.1.1 /// TIMER /// BEGIN ///
// Установить дату и время. // Обязательны 2 аргумента. date и time формата ####-##-## и ##:##:##
static void time_set(const command_t *command) {
    // Обязательны 2 аргумента формата ####-##-## и ##:##:##
    if (command->argc != 2) {
        puts("ERR_ARGS");
        return;
    }

    // Структура со временем
    clock_datetime_t datetime = {0};
    if (!api_parse_datetime(command, &datetime)) {
        puts("ERR_ARGS");
        return;
    }

    // Установка времени 
    if (!clock_set(&datetime)) {
        // Установка времени не удалась
        datetime_status = TIME_NOT_INITIALIZED;
        printf("%s\n", status_name_time(datetime_status)); // Печать статуса
        return;
    }

    // До первого успешного измерения и после сбоя датчика measure отвечает ERR_SENSOR
    // ERR_SENSOR
    
    // Успешная инициализация часов
    datetime_status = TIME_OK;

    // Должен быть ответ
    puts("OK");
}


// Запуск телеметрии вывода времени и даты <period_ms> (мс, милисекунды, 10-3)
static void time_tm(const command_t *command) {
    // Статус результата
    time_status_t status = TIME_BAD_ARGUMENT;

    // Аргумент <period_ms> обязателен
    if (command->argc != 1) {
        printf("%s\n", status_name_time(status)); // Печать статуса
        return; //ранний выход с ошибкой
    }

    // Промежуточное значение периода
    uint32_t requested;   // Сюда возвращается число
    // Проверка на число и перевод строки в число
    bool isNumber = parse_u32(command->argv[0], &requested);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // Сохраняем период
        period_time_ms = requested;
        // Вычисляем следующее время обработки
        next_time_poll_us = platform_time_us(NULL) + (uint64_t)period_time_ms * 1000;
        // Статус операции
        status = TIME_OK;
    }

    // Печать статуса
    printf("%s\n", status_name_time(status));

    /// ТЕОРИЯ /// п4.2.4 ///
    // Нулевой период при запуске выключает опрос. 
    //  Первый опрос назначается через один период от момента команды. 
    //  Период приводится к 64-битному типу до умножения, 
    //  иначе при большом периоде перевод в микросекунды переполнит uint32_t. 
    //  platform_time_us() не использует interface, поэтому ей можно передать NULL
}

// Функция для суперцикла, чтобы запустить телеметрию измерений
void tm_datetime_handle(void) {
    // при нулевом периоде вернуться
    if (period_time_ms == 0) return;


    // Вычисление монотонного времени
    uint64_t now = platform_time_us(NULL);
    // если срок next_poll_us не наступил, вернуться
    if (now < next_time_poll_us) return;

    // Вычисляем следующее время обработки
    next_time_poll_us = now + (uint64_t)period_time_ms * 1000;

    // Проверка на инициализированные часы
    if (datetime_status != TIME_OK) {
        // Вывод, если время через clock.h не определено
        printf("TM %s YYYY-MM-DD DN HH:MM:SS - datetime not initialise\n", status_name_time(datetime_status));
    } else {
        // Получение времени и даты
        // Структура с данными времени
        clock_datetime_t datetime_semple = {0};
        // Получаем текущую дату (ошибка - выход)
        if (!clock_get(&datetime_semple)) {
            printf("TM %s YYYY-MM-DD DN HH:MM:SS - error clock_get()\n", status_name_time(datetime_status));
        };

        // Буферы для хранения даты и времени
        char date_txt[16] = {0};
        char time_txt[9] = {0};
        // Преобразование времени
        clock_format(&datetime_semple, date_txt, 16, time_txt, 9);
        // Печать значения
        printf("TM %s %s %s\n", status_name_time(datetime_status), date_txt, time_txt);
    }
}
/// TASK 5.1.1 /// TIMER /// END ///


/// TASK 5.1.1 /// WEATHER /// BEGIN ///
// Возвращает последние измерения температуры, давления, влажности в Цельсиях, mm ртутного столба, % влажности
static void cmd_measure(const command_t *command) {

    // Проверка на отсутствие аргументов (argc > 1) - запрет вычислений
    if (command->argc != 0) {
        puts("ERR_ARGS");
        return;
    }

    // Возвращаем последние показания
    weather_sample_t data = get_weather_measure();

    // Получаем значение температуры
    int32_t t = data.temperature_deci_c;
    uint32_t magnitude = (uint32_t)(t < 0 ? -(int64_t)t : t);
    // Получаем значение давления
    uint32_t p = data.pressure_mm_hg;
    // Получаем значение влажности
    uint32_t h = data.humidity_deci_pct;

    // Датчик не запускался
    if (p == 0 || h == 0) {
        puts("ERR_SENSOR");
        return;
    }
    
    // Печать показателей
    printf("OK %s%" PRIu32 ".%01" PRIu32 " C, %" PRIu32 " mm Hg, %" PRIu32 ".%01" PRIu32 " %%RH\n",
            t < 0 ? "-" : "", magnitude/10, magnitude%10, p, h/10, h%10);

    /// ТЕОРИЯ п4.2.3 ///
    //  Знак температуры печатается отдельно, а делится модуль значения. 
    //  Иначе при температуре от −1 до 0 °C целая часть станет нулём и минус потеряется.

    // Должна быть следующая печать
    // "OK 27.3 C, 747 mm Hg, 24.5 %RH"
    // Температура должна быть от −40 до 85 °C, давление от 600 до 850 мм рт. ст., влажность от 0 до 100 %.
}
/// TASK 5.1.1 /// WEATHER /// END ///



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
    /// BME280 /// п4.2.1 ///
    {"bme_init"         , "[address]"                   , bme_init          },  // Инициализация датчика BME280 по протоколу i2c и адресу [address], по умолчанию 0x76
    {"bme_id"           , "check chip ID"               , bme_id            },  // Проверка ID датчика (должен быть 0x60)
    {"read_regs"        , "<register> <count>"          , read_regs         },  // Прочитать байты из регистра <register> в количестве <count>
    {"write_reg"        , "<register> <value>"          , write_reg         },  // Записать один байт <value> в регистр <register>
    {"bme_raw"          , "raw T, P and H"              , bme_raw           },  // Измеряет температура, давление, влажность в кодах АЦП
    {"measure_old"      , "T, P and H old"              , measure_old       },  // Измеряет температура, давление, влажность в Цельсиях, Паскалях, % влажности
    {"bme_tm"           , "<period_ms>"                 , bme_tm            },  // Запуск телеметрии датчика BME280 <period_ms> (мс, милисекунды, 10-3)
    /// ILI9341 /// п4.3.1 ///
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
    /// WEATHER /// п5.1.1 ///
    {"measure"          , "Last T, P and H"             , cmd_measure       },  // Возвращает последние измерения температуры, давления, влажности в Цельсиях, mm ртутного столба, % влажности
    /// TIMER /// п5.1.1 ///
    {"time_set"         , "time_set YYYY-MM-DD HH:MM:SS", time_set          },  // Установить дату и время. // Обязательны 2 аргумента. date и time формата ####-##-## и ##:##:##
    {"time_tm"          , "<period_ms>"                 , time_tm           },  // Запуск телеметрии вывода времени и даты <period_ms> (мс, милисекунды, 10-3)
};

// Общее количество команд (вычисляется и сохраняется в константу)
const uint32_t api_command_count = sizeof api_commands / sizeof api_commands[0];
