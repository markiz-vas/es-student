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

// ради типов SDK, [getchar_timeout_us], [PICO_ERROR_TIMEOUT], NULL, uint, _time_us_64()
// #include "pico/stdlib.h"
// заголовочный файл протокола команд
#include "api/api-commands.h"
// заголовочный файл лога информации о приборе // заголовочный файл паспорта прошивки
#include "device/device.h"
// заголовочный файл паспорта прошивки
// #include "firmware/firmware.h"   // lib firmware
#include "firmware.h"               // firmware в корне проекта
// заголовочный файл работы со временем
#include "systime/systime.h"
// заголовочный файл модуля профилирования (время суперцикла)
#include "profiling/profiling.h"
// заголовочный файл состояния светодиода: выключен, горит или мигает
#include "led-task/led-task.h"
// заголовочный файл задача кнопки: нажатие, переключение состояния светодиода
#include "button-task/button-task.h"
// Заголовочный файл задачи вычисления π (пи) с прерыванием на другие процессы
#include "pi-task/pi-task.h"
// заголовочный файл задача замера фронтов: разряжает линию RC-цепи, поднимает её до 2 В и опускает до 1,3 В, измеряя время каждого фронта.
#include "edge-task/edge-task.h"
// заголовочный файл задача обмена по UART.
#include "uart-task/uart-task.h"


// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.
static bool parse_u32(const char *text, uint32_t *value)
{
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




/// CALC_PI /// SATART ///
// Старт вычисления  π 
// аргумент команды не обязателен! Должен быть больше 0! И Числом до 4 294 967 295
static void cmd_pi_start(const command_t *command) {
    uint32_t members_qty = 0;   // Сюда возвращается число
    bool isNumber = false;      // Второй аргумент число
    if (command->argc == 2) {   // Введен ровно один аргумент (cmd + arg)
        // Проверка на число и перевод строки в число
        isNumber = parse_u32(command->argv[0], &members_qty);
    }

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber || command->argc == 1) {
        // Значение по умолчанию (аргумент не задан)
        if (command->argc == 1) members_qty = pi_task_calc_terms();
        // Число больше нуля?
        if (members_qty > 0) {
            // Запуск вычисления π 
            bool isRes = pi_task_start(members_qty);

            // Вывод информации о старте или ошибки, если вычисление уже идёт            
            if (isRes)  printf("pi: started, %u terms\n", (unsigned)members_qty);
            else        printf("error: pi is busy\n");
        } else {
            // Точность должна быть больше нуля
            printf("error: terms must be greater than 0\n");
        }
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        // printf("error: usage pi_start [%s]\n", command->argv[0]);
        printf("error: usage pi_start [terms]\n");
    }
}

// печатает значение π и время расчёта в миллисекундах
static void cmd_pi(const command_t *command) {
    // Получаемые значения
    double   pi   = 0; 
    uint32_t time = 0;
    // получение результата
    bool isRes = pi_task_get_result(&pi, &time);

    // Вычисления не начинались
    if (!isRes) {
        printf("pi: not started\n");
        return; // ранний выход
    }

    // Идут вычисления
    if ((pi == 0) && (time == 0)) {
        printf("pi: running\n");
        return; // ранний выход
    }

    // Вывод результатов вычисления
    printf("pi: %.9f in %u ms\n", pi, (unsigned)time);
}
/// CALC_PI /// END ///

/// DEVICE /// START ///
/// DEVICE /// Информация о приборе ///
// печатаем паспорт устройства
static void device_info(void) {
    // Получаем информацию о приборе
    device_info_t info_d;
    device_get_info(&info_d);

    // Печать
    printf("board: %s\n"    ,   info_d.board      );
    printf("serial: %s\n"   ,   info_d.board_id   );
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n", 
            (unsigned)info_d.manufacturer, (unsigned)info_d.part, (unsigned)info_d.revision);
    printf("pico-sdk: %s\n" ,   info_d.pico_sdk   );
}

// печатаем паспорт проекта
static void firmware_info(void) {
    // Получаем информацию о проекте
    firmware_info_t info_p;
    firmware_get_info(&info_p);

    // Печать
    printf("name: %s\n"         , info_p.firmware_name    );
    printf("version: %s\n"      , info_p.firmware_version );
    printf("project: %s\n"      , info_p.firmware_project );
    printf("repo: %s\n"         , info_p.firmware_repo    );
    printf("TASK: %s\n"         , info_p.task_info        );
    printf("date_build: %s\n"   , info_p.date_build_info  );
    printf("time_build: %s\n"   , info_p.time_build_info  );
    printf("log_level: %s\n"    , info_p.log_level_info   );
}

// печатаем паспорт устройства
static void task_info(bool isAll) {
    // Получаем информацию о приборе
    device_info_t info_d;
    device_get_info(&info_d);
    // Получаем информацию о проекте
    firmware_info_t info_p;
    firmware_get_info(&info_p);

    // Печать
    printf("name: %s\n"         , info_p.firmware_name    );
    printf("version: %s\n"      , info_p.firmware_version );
    printf("project: %s\n"      , info_p.firmware_project );
    printf("repo: %s\n"         , info_p.firmware_repo    );
    // Печать 
    printf("board: %s\n"    ,   info_d.board      );
    printf("serial: %s\n"   ,   info_d.board_id   );
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n", 
            (unsigned)info_d.manufacturer, (unsigned)info_d.part, (unsigned)info_d.revision);
    printf("pico-sdk: %s\n" ,   info_d.pico_sdk   );
    
    // Печать
    if (isAll) {
        printf("TASK: %s\n"         , info_p.task_info        );
        printf("date_build: %s\n"   , info_p.date_build_info  );
        printf("time_build: %s\n"   , info_p.time_build_info  );
        printf("log_level: %s\n"    , info_p.log_level_info   );
    }
}

// Печатаем информацию о приборе и проекте (info)
static void cmd_info(const command_t *command) {
    // if (command->argc >= 1) device_info();
    // if (command->argc >= 2) firmware_info();
    
    // Проверка на количество аргументов
    bool isTask = true;
    if (command->argc >= 2) {
        if (strcmp(command->argv[0], "device"  ) == 0) {device_info()  ; isTask = false;}
        if (strcmp(command->argv[0], "firmware") == 0) {firmware_info(); isTask = false;}
    }
    
    // Печать по заданию 2.3.1
    if (isTask) task_info(command->argc > 1 ? true : false);
}
/// DEVICE /// END ///

/// PROFILING /// START ///
// Печатает монотонное время прибора, в миллисекундах
//  Монотонное время прибора ведёт таймер. Он прибавляет единицу раз в микросекунду, 
//  начиная с момента сброса. Показание счёта возвращает функция _time_us_64()
static void cmd_uptime(const command_t *command) {
    // Печатает монотонное время прибора, в миллисекундах
    printf("uptime: %llu ms\n", systime_ms());
    //  _time_us_64() возвращает uint64_t. Такое число печатают через %llu. 
    //  Деление на 1000 переводит микросекунды в миллисекунды.
}

// PROFILING_ENABLED // START //
#if PROFILING_ENABLED

// Получает из прибора выбранный секундомер
// Печатает имя, кол-во замеров, среднее и максимальное время
static void print_profiling_id(uint32_t id) {
    // Ссылка на секундомер
    profiling_result_t *stopwatch = NULL;
    // Получение ссылки на секундомер
    bool isRun = profiling_get(id, &stopwatch); 

    // Печать (если успех)
    if ((isRun) && (stopwatch)) {
        // Вычисление среднего
        float avg_us = (float)stopwatch->avg_sum / (float)stopwatch->count;
        // печать
        printf("%-11s count %-11u mean %.2f us max %u us\n", 
                stopwatch->name, (unsigned)stopwatch->count, avg_us, (unsigned)stopwatch->max_us);
    } else printf("error: No stopwatch [%u]\n", (unsigned)id);    
}

// Выводит результаты всех заведённых секундомеров с момента сброса [Выбранного секундомера]
static void cmd_profiling(const command_t *command) 
{
    bool isAll  = true;
    uint32_t arg_id = 0;
    // Проверяем второй аргумент
    if (command->argc > 1) {
        // Проверка на число и перевод строки в число
        if (parse_u32(command->argv[0], &arg_id)) {
            isAll = false; // Обращение к выбранному секундомеру
        }// Второй аргумент - число
    }// Больше одного аргумента

    // Печать
    if (isAll) {// Всех
        for (uint32_t id = 0; id <= STOPWATCH_QTY; id++)    // Всех (включая глобальный цикл)
        // for (uint32_t id = 1; id <= STOPWATCH_QTY; id++) // Нет глобального суперцикла
            print_profiling_id(id);
    } else {    // Выбранного
        print_profiling_id(arg_id);
    }
}

#else   // PROFILING_ENABLED // ELSE //
static void cmd_profiling(const command_t *command) {
    printf("profiling is disabled in this build\n");
}
#endif  // PROFILING_ENABLED // FINISH //

// Сбрасывает результаты всех секундомеров [Выбранного секундомера]
static void cmd_profiling_reset(const command_t *command) {
    bool isAll  = true;
    uint32_t arg_id = 0;
    // Проверяем второй аргумент
    if (command->argc > 1) {
        // Проверка на число и перевод строки в число
        if (parse_u32(command->argv[0], &arg_id)) {
            isAll = false; // Обращение к выбранному секундомеру
        }// Второй аргумент - число
    }// Больше одного аргумента

    // Сброс
    if (isAll) {// Всех
        profiling_reset();              
        printf("profiling reset\n");    
    } else {    // Выбранного
        bool isRun = profiling_reset_id(arg_id); 
        if (isRun) printf("profiling reset [%u]\n", (unsigned)arg_id);
        else   printf("error: No stopwatch [%u]\n", (unsigned)arg_id);    
    }
}
/// PROFILING /// END ///

/// LED-TASK /// SATART ///
// вывод состояния светодиода
static void led_state_print(void) {
    // Состояние светодиода
    char* led_state_txt = "unnoun";
    switch (led_task_get_state()) {
    case LED_STATE_ON:    led_state_txt = "on"   ;  break;
    case LED_STATE_OFF:   led_state_txt = "off"  ;  break;
    case LED_STATE_BLINK: led_state_txt = "blink";  break;
    }//switch

    // Период светодиода (ms, милисекунды, 10-3)
    uint32_t period_ms = led_task_get_period_ms();

    // Печать справки по светодиду
    printf("led: %s, period %d ms\n", 
            led_state_txt, (unsigned)period_ms);
}

// включить светодиод (горит)
static void cmd_led_enable(const command_t *command) {
    // Установить состояние светодиода
    led_task_set_state(LED_STATE_ON);
    led_state_print(); // вывод состояния светодиода
}

// выключить светодиод (погас)
static void cmd_led_disable(const command_t *command) {
    // Установить состояние светодиода
    led_task_set_state(LED_STATE_OFF);
    led_state_print(); // вывод состояния светодиода
}

// моргание светодиода (моргает)
static void cmd_led_blink(const command_t *command) {
    // Установить состояние светодиода
    led_task_set_state(LED_STATE_BLINK);
    led_state_print(); // вывод состояния светодиода
}

// установить период светодиода в милисекундах (ms)
static void cmd_led_period(const command_t *command) {
    // Аргумент <period_ms> обязателен
    if (command->argc != 2) {
        printf("error: usage led_period <period_ms>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Период светодиода
    uint32_t period_ms;   // Сюда возвращается число
    // Проверка на число и перевод строки в число
    bool isNumber = parse_u32(command->argv[0], &period_ms);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // Установить период светодиода (period_ms != 0)
        if (led_task_set_period_ms(period_ms)) {
            led_state_print(); // вывод состояния светодиода (успех)
        }else {
            printf("error: period_ms must be greater than 0\n"); //ошибка
        }    
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage led_period <period_ms>\n"); //ошибка
        //printf("error: usage led_period <period_ms> [%s]\n", command->argv[0]);
    }
}
/// LED-TASK /// END ///

/// BUTTON-TASK ///
// Состояние кнопки и число нажатий
// выводит состояние кнопки и число нажатий с момента сброса
static void cmd_button(const command_t *command) {
    // Цикл по всем имеющимся кнопкам
    for (uint32_t btn = 0; btn < BUTTONS_COUNT; btn++) {
        // Состояние кнопки
        char* button_txt = button_task_is_pressed(btn) ? "pressed" : "released";
        // Число нажатий
        uint32_t button_count = button_task_get_press_count(btn);
        // Вывод
        printf("button %u: %s, presses %u\n", (unsigned)(btn+1), button_txt, (unsigned)button_count);
    }
}

/// EDGE-TASK /// END ///
// Вывод результата задачи замера фронта
void print_edge(platform_line_mode_t mode, bool ok, uint32_t rise_us, uint32_t fall_us) {
    if (ok == false) { 
        // Вывод при времени ожидания больше 2 секунд
        printf("edge %s: timeout\n", mode == PLATFORM_LINE_PUSH_PULL ? "pp" : "od");
    } else {
        // Вывод при штатном цикле смены напряжения (перевод из мкс в мс)
        printf("edge %s: rise %.1f ms, fall %.1f ms\n", mode == PLATFORM_LINE_PUSH_PULL ? "pp" : "od", (float)rise_us / 1000.0f, (float)fall_us / 1000.0f);
    }
}

// Устанавливает линию через Двухтактный драйвер (pp) или Открытый сток (od). Параметр 2 обязателен [pp|od]
static void cmd_edge(const command_t *command) {
    // Аргумент <pp|od> обязателен
    if (command->argc != 2) {
        printf("error: usage edge pp|od\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Проверка второго параметра на допустимыез значения [pp|od]
    if (strcmp(command->argv[0], "pp") == 0 || strcmp(command->argv[0], "od") == 0) {
        // Информация о состоянии линии (режим линии)
        platform_line_mode_t line_mode = (strcmp(command->argv[0], "pp") == 0) ? PLATFORM_LINE_PUSH_PULL : PLATFORM_LINE_OPEN_DRAIN;

        // Запуск задачи замера фронтов (результат печатаестя функцией print_edge - обратный вызов)
        bool task_started = edge_task_start(line_mode, print_edge);
        // Если задача не запущена, значит она занята
        if (!task_started) {
            printf("error: edge is busy\n"); //ошибка
            return;
        }
    } else {
        printf("error: usage edge pp|od\n"); //ошибка
    }
}
/// EDGE-TASK /// END ///


/// UART-TASK /// END ///
// print_bytes(): байты подряд, непечатные (isprint() == 0) — точкой
void print_bytes(const uint8_t *data, size_t size) {
    printf("rx: ");
    for (uint32_t i = 0; i < size; i++) {
        if (isprint(data[i]) == 0)
            printf(".");
        else
            printf("%c", (char)data[i]);
    }
    printf(" ");
}

// print_errors(): err: none или err: и через пробел FE, PE, BE, OE по битам признаков
void print_errors(uint32_t errors) {
    printf("err: ");

    // Ошибок нет
    if (errors == 0) {
        printf("none");
    } else {
        // Ошибки через пробел FE, PE, BE, OE по битам признаков
        if (errors & (1u << PLATFORM_UART_FE)) printf("FE "); // if (errors & (1u << 0))            
        if (errors & (1u << PLATFORM_UART_PE)) printf("PE "); // if (errors & (1u << 1))            
        if (errors & (1u << PLATFORM_UART_BE)) printf("BE "); // if (errors & (1u << 2))
        if (errors & (1u << PLATFORM_UART_OE)) printf("OE "); // if (errors & (1u << 3))
    }

    printf("\n");
}

// cmd_loop(): аргумент internal или pins, иначе error: usage loop internal|pins
// platform_uart_loop_set(), ответ loop: <аргумент>
static void cmd_loop(const command_t *command) {
// Аргумент <internal|pins> обязателен
    if (command->argc != 2) {
        printf("error: usage loop internal|pins\n"); //ошибка
        return; //ранний выход с ошибкой
    }

     // Проверка второго параметра на допустимыез значения [internal|pins]
    if (strcmp(command->argv[0], "internal") == 0 || strcmp(command->argv[0], "pins") == 0) {
        // Флаг петли
        bool internal = strcmp(command->argv[0], "internal") == 0;
        // true — петля LBE внутри UART0, выводы GP0 и GP1 модулю не отданы;
        // false — петли нет, выводы отданы UART0
        platform_uart_loop_set(internal);
        // Печать флага
        printf("loop: %s\n", command->argv[0]);
    } else {
        printf("error: usage loop internal|pins\n"); //ошибка
    }
}

// print_echo(): rx: <принятое> <признаки>, например rx: ping err: none
static void print_echo(const uint8_t *data, size_t size, uint32_t errors) {
    print_bytes(data, size);    // буфер и размер
    print_errors(errors);       // количество обшибок
}

// cmd_echo(): аргумент не один — error: usage echo <text>
// строка длиннее 32 символов — error: text longer than 32
// задача не приняла обмен — error: uart is busy
// иначе обмен UART0 → UART0 с функцией print_echo
static void cmd_echo(const command_t *command) {
    // предел очереди приема UART
    #define UART_MAX_TXT 32

    // Проверка, что есть второй аргумент
    if (command->argc == 2) {
        // Длина строки не превышает максимум (32)
        if (strlen(command->argv[0]) <= UART_MAX_TXT) {
            // Запущена ли задача?
            bool started = uart_task_start(PLATFORM_UART0, PLATFORM_UART0, (const uint8_t *)command->argv[0], strlen(command->argv[0]), print_echo);
            if (!started) {
                printf("error: uart is busy\n"); //ошибка
            }
        } else {
            printf("error: text longer than %d\n", UART_MAX_TXT); //ошибка
        }
    } else {
        printf("error: usage echo <text>\n"); //ошибка
    }
}
/// UART-TASK /// END ///



// Массив команд для декодирования COM-порта
const api_command_t api_commands[] = {
    // "имя команды"    , "описание команды (латиница!)"            , функция-обратный вызов},  // Описание команды (кирилица!)
    {"info"             , "device passport [device, firmware, all]" , cmd_info              },  // Паспорт устройства (2-й аргумент - паспорт проекта)
    {"uptime"           , "time since reset"                        , cmd_uptime            },  // Печатает монотонное время прибора, в миллисекундах
    {"led_enable"       , "enable led (on)"                         , cmd_led_enable        },  // Включить светодиод (горит)
    {"led_disable"      , "disable led (off)"                       , cmd_led_disable       },  // Выключить светодиод (потух)
    {"led_blink"        , "make led blink (period in ms)"           , cmd_led_blink         },  // Моргание светодиода (моргает)
    {"led_period"       , "set period blink in ms: led_period (ms)" , cmd_led_period        },  // Установить период светодиода в милисекундах (ms)
    {"button"           , "button status and count of presses"      , cmd_button            },  // Состояние кнопки и число нажатий
    {"pi_start"         , "start calculate pi: pi_start [terms]"    , cmd_pi_start          },  // Старт вычисления  π 
    {"pi"               , "print pi and time calc in ms"            , cmd_pi                },  // Печатает значение π и время расчёта в миллисекундах
    {"profiling"        , "print all stopwatches [id_stopwatch]"    , cmd_profiling         },  // Выводит результаты всех заведённых секундомеров с момента сброса [Выбранного секундомера]
    {"profiling_reset"  , "reset all stopwatches [id_stopwatch]"    , cmd_profiling_reset   },  // Сбрасывает результаты всех секундомеров [Выбранного секундомера]
    {"edge"             , "rise and fall of the RC line: edge pp|od", cmd_edge              },  // Устанавливает линию через Двухтактный драйвер (pp) или Открытый сток (od). Параметр 2 обязателен [pp|od]
    { "loop"            , "UART0 loopback: loop internal|pins"      , cmd_loop              },  // Установить работу UART0 как петли (или нет петли) [internal|pins]
    { "echo"            , "text through UART0 and back: echo <text>", cmd_echo              },  // Запуск задачи через петлю, что ввели, то и вернуло в консоль
};

// Общее количество команд (вычисляется и сохраняется в константу)
const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);



