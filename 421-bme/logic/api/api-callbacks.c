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

// Печатаем информацию о приборе и проекте (info)
static void cmd_info(const command_t *command) {
// Печать
    printf("name: %s\n"   , FIRMWARE_NAME    );
    printf("version: %s\n", FIRMWARE_VERSION );
    printf("project: %s\n", FIRMWARE_PROJECT );
    printf("repo: %s\n"   , FIRMWARE_REPO    );
    printf("TASK: %s\n"   , TASK_INFO        );
}


// Массив команд для декодирования COM-порта
const api_command_t api_commands[] = {
    // "имя команды"    , "описание команды (латиница!)"            , функция-обратный вызов},  // Описание команды (кирилица!)
    {"info"             , "device passport [device, firmware, all]" , cmd_info              },  // Паспорт устройства (2-й аргумент - паспорт проекта)
};

// Общее количество команд (вычисляется и сохраняется в константу)
const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);



