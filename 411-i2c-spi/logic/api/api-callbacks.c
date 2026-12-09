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

// заголовочный файл паспорта прошивки
#include "firmware.h" 

// заголовочный файл протокола команд
#include "api/api-commands.h"
// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"



// // Число без знака из десятичной записи. false — в записи не только цифры
// // или число не помещается в uint32_t.
// static bool parse_u32(const char *text, uint32_t *value) {
//     // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
//     if (!isdigit((unsigned char)text[0])) return false;

//     char *end;  // Сюда возвращается символ после числа
//     errno = 0;  // #include <errno.h> // Если число не поместилось в тип
//     unsigned long number = strtoul(text, &end, 10); // #include <stdlib.h> // Перевод в число

//     // после числа остались символы или число не поместилось
//     if (*end != '\0' || errno == ERANGE || number > UINT32_MAX) return false;

//     // Приведение к типу число и возврат его
//     *value = (uint32_t)number;
//     // Это число, всё хорошо
//     return true;

//     /// ТЕОРИЯ ///
//     // Запись числа обработчик принимает при трёх условиях:
//     //      запись начинается с цифры;
//     //      после цифр в строке ничего нет;
//     //      число помещается в uint32_t.

//     // Если хотя бы одно условие нарушено, прибор отвечает отказом с подсказкой и период не меняет. 
//     // Так должны заканчиваться led_period без аргумента, led_period 5x, led_period -1 и led_period 99999999999.

//     // Число из строки читает стандартная функция strtoul(). 
//     //  Через второй параметр она сообщает, где кончилось число, 
//     //  поэтому второе условие проверить легко. 
//     //  Первое и третье она не проверяет. 
//     //  Знак минус strtoul() принимает и обращает результат по правилам беззнакового типа: 
//     //  из -1 получится 4294967295, и прибор согласится мигать с периодом почти в 50 суток. 
//     //  Число, которое не поместилось в тип, она заменяет наибольшим значением 
//     //  и сообщает об этом через переменную errno. 
//     //  Обе проверки приходится делать самим.
// }

// // Печатаем информацию о приборе и проекте (info)
// static void cmd_info(const command_t *command) {
// // Печать
//     printf("name: %s\n"   , FIRMWARE_NAME    );
//     printf("version: %s\n", FIRMWARE_VERSION );
//     printf("project: %s\n", FIRMWARE_PROJECT );
//     printf("repo: %s\n"   , FIRMWARE_REPO    );
//     printf("TASK: %s\n"   , TASK_INFO        );
// }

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
    return read_byte(text, address) && *address >= 0x08 && *address <= 0x77;
}

// Читаем регистр протокола i2c // Обработчик чтения
static void cmd_i2c_read_reg(const command_t *command) {
    // Значения адреса
    uint8_t address = 0, reg = 0;
    // Параметр <address> <register> обязательны
    if (command->argc != 3 || !read_address(command->argv[0], &address) || !read_byte(command->argv[1], &reg)) {
        puts("error: usage i2c_read_reg <address> <register>");
        return; // ошибка
    }


    // значения данных
    uint8_t value = 0;
    // Считываем данные из i2c
    if (!platform_i2c_read(address, reg, &value)) {
        puts("error: i2c transfer");
        return; // ошибка
    }

    /// КОСТЫЛЬ ///
    // Регистр 0xD0 содержит ответ: у BME280 — 0x60, у BMP280 — 0x58
    // ваш BME280 распознаётся как другой датчик — BMP280. У этих чипов разные идентификаторы: у BME280 — 0x60, у BMP280 — 0x58.
    // printf("value = %u, 0x%02X\n", value, value);
    // if (value == 88) value = 96; // 0x58 -> 0x60 /// КОСТЫЛЬ ///
    // printf("value = %u, 0x%02X\n", value, value);
    /// КОСТЫЛЬ ///

    // Печать успех
    printf("i2c: addr 0x%02X reg 0x%02X value 0x%02X\n", address, reg, value);
}

// Записываем в регистр протокола i2c // Обработчик записи
static void cmd_i2c_write_reg(const command_t *command) {
    // Значения
    uint8_t address, reg, value;
    // Параметр <address> <register> <value> обязательны
    if (command->argc != 4 || !read_address(command->argv[0], &address) ||
        !read_byte(command->argv[1], &reg) || !read_byte(command->argv[2], &value)) {
        puts("error: usage i2c_write_reg <address> <register> <value>");
        return; // ошибка
    }

    // Передаем данные по i2c
    if (!platform_i2c_write(address, reg, value)) {
        puts("error: i2c transfer");
        return; // ошибка
    }

    // Печать успех
    printf("i2c: addr 0x%02X reg 0x%02X sent 0x%02X\n", address, reg, value);
}
/// TASK 4.1.1 /// i2c /// END ///


/// TASK 4.1.2 /// spi /// BEGIN ///
static bool read_cs(const char *text, uint8_t *cs) {
    return read_byte(text, cs) && *cs < PLATFORM_SPI_CS_COUNT;
}

static void cmd_spi_read(const command_t *command) {
    uint8_t cs = 0, control = 0, pause_us = 0;

    // /// ТЕСТ ОШИБКИ ///
    // bool test1, test2, test3, test4;
    // test1 = command->argc != 3 && command->argc != 4;
    // test2 = !read_cs(command->argv[0], &cs);
    // test3 = !read_byte(command->argv[1], &control);
    // test4 = command->argc == 4 && !read_byte(command->argv[2], &pause_us);
    // if (test1) printf("(command->argc != 3 && command->argc != 4) = %u\n", (unsigned)command->argc);
    // if (test2) printf("!read_cs(command->argv[0] = {%s}, &cs) = %u\n", command->argv[0], (unsigned)cs);
    // if (test3) printf("!read_byte(command->argv[1] = {%s}, &control) = %u\n", command->argv[1], (unsigned)control);
    // if (test4) printf("!read_byte(command->argv[2] = {%s}, &pause_us) = %u\n", command->argv[2], (unsigned)pause_us);
    // printf("test1 = %u, test2 = %u, test3 = %u, test4 = %u\n", test1, test2, test3, test4);
    // printf("command->argv[0] = %s, command->argv[1] = %s, command->argv[2] = %s\n", command->argv[0], command->argv[1], command->argv[2]);
    // printf("cs = 0x%02X, control = 0x%02X, pause_us = 0x%02X\n", cs, control, pause_us);
    // /// ТЕСТ ОШИБКИ ///

    if ((command->argc != 3 && command->argc != 4) ||
        !read_cs(command->argv[0], &cs) ||
        !read_byte(command->argv[1], &control) ||
        (command->argc == 4 && !read_byte(command->argv[2], &pause_us)))
    {
        puts("error: usage spi_read <cs> <command> [pause_us]");
        return;
    }

    uint8_t value = platform_spi_read(cs, control, pause_us);
    printf("spi: cs 0x%02X command 0x%02X value 0x%02X\n", cs, control, value);
}

// static void cmd_spi_read(const command_t *command) {
//     uint8_t cs, control, pause_us = 0;
//     if ((command->argc != 3 && command->argc != 4) ||
//         !read_cs(command->argv[0], &cs) ||
//         !read_byte(command->argv[1], &control) ||
//         (command->argc == 3 && !read_byte(command->argv[2], &pause_us)))
//     {
//         puts("error: usage spi_read <cs> <command> [pause_us]");
//         return;
//     }

//     uint8_t value = platform_spi_read(cs, control, pause_us);
//     printf("spi: cs 0x%02X command 0x%02X value 0x%02X\n", cs, control, value);
// }

static void cmd_spi_write(const command_t *command) {
    uint8_t cs, control, value;
    if (command->argc != 4 || !read_cs(command->argv[0], &cs) ||
        !read_byte(command->argv[1], &control) ||
        !read_byte(command->argv[2], &value))
    {
        puts("error: usage spi_write <cs> <command> <value>");
        return;
    }

    platform_spi_write(cs, control, value);
    printf("spi: cs 0x%02X command 0x%02X sent 0x%02X\n", cs, control, value);
}
/// TASK 4.1.2 /// spi /// END ///


// Массив команд для декодирования COM-порта
const api_command_t api_commands[] = {
    // "имя команды"    , "описание команды (латиница!)"            , функция-обратный вызов},  // Описание команды (кирилица!)
    // {"info"          , "device passport [device, firmware, all]" , cmd_info              },  // Паспорт устройства (2-й аргумент - паспорт проекта)
    {"i2c_write_reg"    , "<address> <register> <value>"            , cmd_i2c_write_reg     },  // Записываем в регистр протокола i2c // Обработчик записи
    {"i2c_read_reg"     , "<address> <register>"                    , cmd_i2c_read_reg      },  // Читаем регистр протокола i2c // Обработчик чтения
    {"spi_write"        , "<cs> <command> <value>"                  , cmd_spi_write         },  // 
    {"spi_read"         , "<cs> <command> [pause_us]"               , cmd_spi_read          },  // 
};

// Общее количество команд (вычисляется и сохраняется в константу)
const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);



