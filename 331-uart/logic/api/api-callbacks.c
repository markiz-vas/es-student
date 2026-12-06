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
// заголовочный файл задача захвата блока: запускает захват блока отсчётов через DMA
#include "block-task/block-task.h"


// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.
static bool parse_u32(const char *text, uint32_t *value) {
    // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
    if (!isdigit((unsigned char)text[0])) return false;

    char *end;  // Сюда возвращается символ после числа
    errno = 0;  // #include <errno.h> // Если число не поместилось в тип
    unsigned long number = strtoul(text, &end, 10); // #include <stdlib.h> // Перевод в число unsigned long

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

// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в int32_t.
static bool parse_int32(const char *text, int32_t *value) {
    char *end;  // Сюда возвращается символ после числа
    errno = 0;  // #include <errno.h> // Если число не поместилось в тип
    long number = (long)strtoul(text, &end, 10); // #include <stdlib.h> // Перевод в число unsigned long

    // после числа остались символы или число не поместилось
    if (*end != '\0' || errno == ERANGE || number > INT32_MAX || number < (-1*INT32_MAX) ) return false;

    // Приведение к типу число и возврат его
    *value = (int32_t)number;
    // Это число, всё хорошо
    return true;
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
static void cmd_profiling(const command_t *command) {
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


/// TASK 3.3.2 /// TASK 3.3.3 /// TASK 3.3.4 /// UART-TASK /// END ///
// Печать буфер данных
void print_bytes(const uint8_t *data, size_t size, char *prefix) {
    // print_bytes(): байты подряд, непечатные (isprint() == 0) — точкой
    // printf("rx: ");
    printf("%s", prefix);
    for (uint32_t i = 0; i < size; i++) {
        if (isprint(data[i]) == 0)
            printf(".");
        else
            printf("%c", (char)data[i]);
    }
    printf(" ");
}

// Печать ошибок протокола UART
void print_errors(uint32_t errors) {
    // print_errors(): err: none или err: и через пробел FE, PE, BE, OE по битам признаков
    printf("err: ");

    // Ошибок нет
    if (errors == 0) {
        printf("none");
    } else {
        // Ошибки через пробел FE, PE, BE, OE по битам признаков
        // if (errors & (1u << 0)) printf("FE ");     // 0 - это биты (0001), проверка сдвигом
        // if (errors & (1u << 1)) printf("PE ");     // 1 - это биты (0010), проверка сдвигом
        // if (errors & (1u << 2)) printf("BE ");     // 2 - это биты (0100), проверка сдвигом
        // if (errors & (1u << 3)) printf("OE ");     // 3 - это биты (1000), проверка сдвигом
        if (errors & PLATFORM_UART_FE) printf("FE "); // 1 - это не биты, это значения в 10-й системе (0001)
        if (errors & PLATFORM_UART_PE) printf("PE "); // 2 - это не биты, это значения в 10-й системе (0010)
        if (errors & PLATFORM_UART_BE) printf("BE "); // 4 - это не биты, это значения в 10-й системе (0100)
        if (errors & PLATFORM_UART_OE) printf("OE "); // 8 - это не биты, это значения в 10-й системе (1000)
    }

    printf("\n");
}

// Установить работу UART0 как петли (или нет петли) [internal|pins]
static void cmd_loop(const command_t *command) {
    // cmd_loop(): аргумент internal или pins, иначе error: usage loop internal|pins
    // platform_uart_loop_set(), ответ loop: <аргумент>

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

// Печать эхо (данные из буфера и ошибки) (обратный вызов)
static void print_echo(const uint8_t *data, size_t size, uint32_t errors) {
    // print_echo(): rx: <принятое> <признаки>, например rx: ping err: none
    print_bytes(data, size, "rx: ");    // буфер и размер + prefix
    print_errors(errors);               // количество обшибок + "\n"
}

// Запуск задачи через петлю, что ввели, то и вернуло в консоль
static void cmd_echo(const command_t *command) {
    // cmd_echo(): аргумент не один — error: usage echo <text>
    // строка длиннее 32 символов — error: text longer than 32
    // задача не приняла обмен — error: uart is busy
    // иначе обмен UART0 → UART0 с функцией print_echo
    
    // предел очереди приема UART
    #define UART_MAX_TXT 32

    // Проверка, что есть второй аргумент
    if (command->argc == 2) {
        // Длина строки не превышает максимум (32)
        if (strlen(command->argv[0]) <= UART_MAX_TXT) {
            // Запущена ли задача?
            // Приводим входящий текст к битам (const uint8_t *) и передаем его в функцию uart_task_start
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

// Печать принятого на входе UART0 (обратный вызов)
static void print_link_back(const uint8_t *data, size_t size, uint32_t errors) {
    // print_link_back(): 1->0: <принятое> <признаки>
    print_bytes(data, size, "1->0: ");  // буфер и размер + prefix
    print_errors(errors);               // количество обшибок + "\n"
}

// Печать принятого на входе UART1 и вызов отправки данных назад в UART0 (обратный вызов)
static void print_link_forth(const uint8_t *data, size_t size, uint32_t errors) {
    // print_link_forth(): 0->1: <принятое> <признаки>, затем обмен UART1 → UART0 с принятыми байтами и функцией print_link_back
    print_bytes(data, size, "0->1: ");  // буфер и размер + prefix
    print_errors(errors);               // количество обшибок + "\n"

    // Приводим входящий текст к битам (const uint8_t *) и передаем его в функцию uart_task_start
    bool started = uart_task_start(PLATFORM_UART1, PLATFORM_UART0, data, size, print_link_back);
    if (!started) {
        printf("error: uart is busy\n"); //ошибка
    }
}


// Передать текст от UART0 в UART1 и обратно
static void cmd_link(const command_t *command) {
    // cmd_link(): проверки аргумента как у echo, обмен UART0 → UART1 с print_link_forth
    
    // предел очереди приема UART
    #define UART_MAX_TXT 32

    // Проверка, что есть второй аргумент
    if (command->argc == 2) {
        // Длина строки не превышает максимум (32)
        if (strlen(command->argv[0]) <= UART_MAX_TXT) {
            // Запущена ли задача?
            // Приводим входящий текст к битам (const uint8_t *) и передаем его в функцию uart_task_start
            bool started = uart_task_start(PLATFORM_UART0, PLATFORM_UART1, (const uint8_t *)command->argv[0], strlen(command->argv[0]), print_link_forth);
            if (!started) {
                printf("error: uart is busy\n"); //ошибка
            }
        } else {
            printf("error: text longer than %d\n", UART_MAX_TXT); //ошибка
        }
    } else {
        printf("error: usage link <text>\n"); //ошибка
    }
}

// Сдвиг скорости передачи данных UART1 в бодах, параметр задаётся в процентах. Ограничение: [-50%..+50%]
static void cmd_baud_shift(const command_t *command) {
    // cmd_baud_shift(): аргумент не одно целое число — error: usage baud_shift <percent>
    // процент вне −50..50 — error: percent must be -50..50
    // скорость UART1 = 115200 * (100 + процент) / 100,
    // ответ baud_shift: uart1 <скорость из platform_uart_baud_set()> baud
    
    // Аргумент <percent> обязателен
    if (command->argc != 2) {
        printf("error: usage baud_shift <percent>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Проценты изменения скорости UART
    int32_t percent;   // Сюда возвращается число
    // Проверка на число и перевод строки в число (может быть отрицательным)
    bool isNumber = parse_int32(command->argv[0], &percent);

    // Это число? 
    if (isNumber) {
        // Установить изменение скорости (-50 <= percent <= 50)
        if (percent < -50 || percent > 50) {
            printf("error: percent must be -50..50\n"); //ошибка
        }else {
            // скорость в бодах
            #define UART_BAUD 115200
            // Вычисляем новую скорость с учетом процентов
            uint32_t uart_baud = UART_BAUD * (100 + percent) / 100;
            // Установка скорости (возвращает скорость, которая получилась после округления делителя)
            uint32_t baud = platform_uart_baud_set(PLATFORM_UART1, uart_baud);
            // Печать ответа
            printf("baud_shift: uart1 %u baud\n", (unsigned)baud);
        }//(-50 <= percent <= 50)    
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage baud_shift <percent>\n"); //ошибка
        //printf("error: usage led_period <period_ms> [%s]\n", command->argv[0]);
    }
}

// строка команды text: ровно 32 символа, столько же мест в очереди приёма
static const char text_line[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
// строка команды text: ровно 64 символа, вдвое больше, чем в очереди приёма
static const char text_line64[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV0123456789ABCDEFGHIJKLMNOPQRSTUV";

// Печать текста с учетом размера буфера (обратный вызов)
static void print_text(const uint8_t *data, size_t size, uint32_t errors) {
    // print_text(): text: <число байтов> chars <принятое> <признаки>
    printf("text: %u", (unsigned)size); // печать длину байт (без перевода на следующую строку)
    print_bytes(data, size, " chars "); // буфер и размер + prefix
    print_errors(errors);               // количество обшибок + "\n"
}

// Передать 32 символа из UART1 в UART0 с заданными параметрами (тест передачи text_line)
static void cmd_text(const command_t *command) {
    // cmd_text(): обмен UART1 → UART0 со строкой text_line и функцией print_text
    
    // предел очереди приема UART
    #define UART_MAX_TXT 32

    // Длина строки не превышает максимум (32)
    if (strlen(text_line) <= UART_MAX_TXT) {
        // Запущена ли задача?
        // Приводим входящий текст к битам (const uint8_t *) и передаем его в функцию uart_task_start
        bool started = uart_task_start(PLATFORM_UART1, PLATFORM_UART0, (const uint8_t *)text_line, strlen(text_line), print_text);
        if (!started) {
            printf("error: uart is busy\n"); //ошибка
        }
    } else {
        printf("error: text longer than %d\n", UART_MAX_TXT); //ошибка
    }
}

// Настройка четности, два аргумента: <rx>-UART0 <tx>-UART1 (none|even|odd)
static void cmd_parity(const command_t *command) {
    // cmd_parity(): два аргумента из none, even, odd, иначе error: usage parity none|even|odd none|even|odd
    // первый — UART0, приёмник text, второй — UART1, передатчик text,
    // ответ parity: uart0 <первый>, uart1 <второй>
    
    // Аргумент <rx> <tx> обязателен
    if (command->argc != 3) {
        printf("error: usage parity none|even|odd none|even|odd\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Проверка второго и третьего параметра на допустимыез значения [none|even|odd]
    if (strcmp(command->argv[0], "none") == 0 || strcmp(command->argv[0], "even") == 0 || strcmp(command->argv[0], "odd") == 0 || 
        strcmp(command->argv[1], "none") == 0 || strcmp(command->argv[1], "even") == 0 || strcmp(command->argv[1], "odd") == 0) {
        
        // Режим четности
        platform_parity_t parity0;
        platform_parity_t parity1;
        if (strcmp(command->argv[0], "none") == 0) parity0 = PLATFORM_PARITY_NONE;
        if (strcmp(command->argv[1], "none") == 0) parity1 = PLATFORM_PARITY_NONE;
        if (strcmp(command->argv[0], "even") == 0) parity0 = PLATFORM_PARITY_EVEN;
        if (strcmp(command->argv[1], "even") == 0) parity1 = PLATFORM_PARITY_EVEN;
        if (strcmp(command->argv[0], "odd" ) == 0) parity0 = PLATFORM_PARITY_ODD ;
        if (strcmp(command->argv[1], "odd" ) == 0) parity1 = PLATFORM_PARITY_ODD ;

        // Установить работу с битом четности
        platform_uart_parity_set(PLATFORM_UART0, parity0);
        platform_uart_parity_set(PLATFORM_UART1, parity1);
        // Печать
        printf("parity: uart0 %s, uart1 %s\n", command->argv[0], command->argv[1]);
    } else {
        printf("error: usage parity none|even|odd none|even|odd\n"); //ошибка
    }
}


// Переменная с типом аргумента прерывания [irq|poll]
static volatile bool rx_has_data;

// Печать двойного буфера (обратный вызов)
static void print_block(const uint8_t *data, size_t size, uint32_t errors) {
    // print_block(): прерывание приёма запретить;
    // match — байты есть и совпадают с первыми байтами блока (memcmp);
    // block <irq|poll>: <принято>/64 <match|mismatch>, <признаки>

    // блок команды block — 64 байта, вдвое длиннее очереди приёма
    #define BLOCK_SIZE 64

    // запретить прерывание
    platform_uart_rx_irq_set(false);

    // Проверка на совпадение строк
    int memcmp_text = memcmp(data, text_line64, size);

    // Вывод строки (ответа)
    printf("block %s: ", rx_has_data ? "irq" : "poll");     // флага прерывания
    printf("%u/%u ", (unsigned)size, BLOCK_SIZE);           // Количество принятых байт
    printf("%s, ", memcmp_text == 0 ? "match" : "mismatch");// Совпали ли начальные байты
    print_errors(errors);                                   // количество обшибок + "\n"
}



// Передать 64 байта. от UART1 до UART0. irq - включает обработку переполнения буфера, poll - потеря байт при переполнении
static void cmd_block(const command_t *command) {
    // cmd_block(): аргумент irq или poll, иначе error: usage block irq|poll
    // заполнить блок номерами, прерывание приёма по аргументу,
    // обмен UART1 → UART0 с функцией print_block;
    // задача не приняла обмен — запретить прерывание, error: uart is busy

    // Аргумент <internal|pins> обязателен
    if (command->argc != 2) {
        printf("error: usage block irq|poll\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // предел очереди приема UART
    #define UART_MAX_TXT 32
    // блок команды block — 64 байта, вдвое длиннее очереди приёма
    #define BLOCK_SIZE 64

    // Проверка второго параметра на допустимыез значения [irq|poll]
    if (strcmp(command->argv[0], "irq") == 0 || strcmp(command->argv[0], "poll") == 0) {
        // Флаг события (прерывание будет генерироваться при заполнении входного FIFO (Receive FIFO Buffer))
        rx_has_data = strcmp(command->argv[0], "irq") == 0;
        // вкл/откл прерывание по заполнению очереди
        platform_uart_rx_irq_set(rx_has_data);
        // Запущена ли задача?
        // Приводим входящий текст к битам (const uint8_t *) и передаем его в функцию uart_task_start
        bool started = uart_task_start(PLATFORM_UART1, PLATFORM_UART0, (const uint8_t *)text_line64, strlen(text_line64), print_block);
        if (!started) {
            // задача не приняла обмен — запретить прерывание
            platform_uart_rx_irq_set(false);
            printf("error: uart is busy\n"); //ошибка
        }
    } else {
        printf("error: usage block irq|poll\n"); //ошибка
    }
}
/// TASK 3.3.2 /// TASK 3.3.3 /// TASK 3.3.4 /// UART-TASK /// END ///


/// TASK 3.3.5 /// SCOPE-UART /// TASK 3.2.3 /// BLOCK-TASK /// BEGIN ///
// осциллограмма команды scope: блок АЦП на 8,2 мс и текст, который помещается в него на самой медленной скорости
// SCOPE_SAMPLES  - размер буфера 4096 байт
// SCOPE_BAUD_MIN - минимальная скорость 9600 бод (бит/сек)
// SCOPE_TEXT_MAX - размер текста (4 символа, 4 байта)
#define SCOPE_SAMPLES PLATFORM_BLOCK_MAX
#define SCOPE_BAUD_MIN 9600
#define SCOPE_TEXT_MAX 4
// скорость в бодах
#define UART_BAUD 115200

// предел очереди приема UART
#define UART_MAX_TXT 32
// Значения задачи uart-task (Принятого на вход UART)
static uint8_t  uart_data[UART_MAX_TXT];    // буфер для UART
static size_t   uart_size;                  // количество байт в буфере UART
static uint32_t uart_errors;                // ошибки передачи по UART
uint32_t uart0_baud, uart1_baud;            // Скорости работы UART0, UART1

// Сохранить принятые значения в буфер и переменные ошибок
static void print_scope_rx(const uint8_t *data, size_t size, uint32_t errors) {
    // print_scope_rx(): запомнить принятое UART1 и признаки ошибок

    // Защита от слишком большого буфера
    if (size > UART_MAX_TXT) return;

    // Защита от NULL
    if (data) {
        // запомнить принятое UART1 и признаки ошибок
        uart_size   = size;
        uart_errors = errors;
        // Сохранение переданных байт
        for (uint32_t i = 0; i < uart_size; i++) {
            uart_data[i] = data[i]; // перенос каждого байта
        }
    }//data
}

// Печать задачи заполнения буфера (печать информации о буфере) (обратный вызов функции)
static void print_scope(const uint16_t *samples, uint32_t count, uint32_t time_us) {
    // print_scope(): вернуть обоим модулям 115 200 бит/с;
    // scope: <отсчётов> samples, <частота> Hz, <скорость> baud, uart1 <принятое> <признаки>
    // затем отсчёты по 16 в строке через пробел, последней строкой scope: end

    // вернуть обоим модулям 115 200 бит/с;
    platform_uart_baud_set(PLATFORM_UART0, UART_BAUD);
    platform_uart_baud_set(PLATFORM_UART1, UART_BAUD);

    // расчёт частоты count / time_us
    uint64_t scope_rate = (uint64_t)count * 1000000 / time_us;

    // scope: <отсчётов> samples, <частота> Hz, <скорость> baud, uart1 <принятое> <признаки>
    printf("scope: %u samples, %u Hz, %u baud, ", // печать без перевода на следующую строку
            (unsigned)count, (unsigned)scope_rate, (unsigned)uart0_baud); 
    // Печать сохраненных функцией print_scope_rx <принятое> <признаки>
    print_bytes(uart_data, uart_size, "uart1 ");  // буфер и размер + prefix
    print_errors(uart_errors);                    // количество обшибок + "\n"

    // затем отсчёты по 16 в строке через пробел (первая от 0 до 15)
    uint32_t start  = 0;
    uint32_t finish = (count > 15) ? 15 : count-1;
    // цикл по количеству отсчётов
    while (start < count) {
        // Вывод 16 кодов в одной строке
        for (uint32_t i = start; i <= finish; i++) {
            printf("%u", (unsigned)samples[i]);
            (i == finish) ? printf("\n") : printf(" ");
        }
        // Переход к следующим 16 кодам
        start  += 16;
        finish += 16;
        // Проверка финиша на максимум
        if (finish > count-1) finish = count-1;
    }// while

    // последней строкой scope: end
    printf("scope: end\n");
}


// Команда запускает захват значений АЦП при передаче от UART0 до UART1. Два аргумента, скорость 9600..115200 и текст до четырёх символов
static void cmd_scope(const command_t *command) {
    // cmd_scope(): два аргумента, скорость 9600..115200 и текст до четырёх символов,
    // иначе error: usage scope <baud> <text>
    // скорость обоим модулям, захват с функцией print_scope;
    // захват не начат — вернуть 115 200 бит/с, error: adc busy;
    // передача UART0 → UART1 с функцией print_scope_rx

    // Идёт предыдущий таймер
    if (platform_adc_busy()) {          // АЦП занят
        printf("error: adc busy\n");    // Печать ошибки
        return;                         // Ранний выход
    }

    // Аргументы <baud> <text> обязательны
    if (command->argc != 3) {
        printf("error: usage scope <baud> <text>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Проверка второго аргумента на корректность (до 4 символов)
    if (strlen(command->argv[1]) > SCOPE_TEXT_MAX) {
        printf("error: usage scope <baud> <text>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Скорость
    uint32_t baud;         // Сюда возвращается число 0
    // Проверка на число и перевод строки в число
    bool isNumber = parse_u32(command->argv[0], &baud);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // скорость 9600..115200
        if (baud < SCOPE_BAUD_MIN || baud > UART_BAUD) {
            printf("error: usage scope <baud> <text>\n"); //ошибка
            return; //ранний выход с ошибкой
        }

        // Установка скорости обоим модулям UART (возвращает скорость, которая получилась после округления делителя)
        uart0_baud = platform_uart_baud_set(PLATFORM_UART0, baud);
        uart1_baud = platform_uart_baud_set(PLATFORM_UART1, baud);

        // захват с функцией print_scope, ответ придёт, когда блок будет готов
        if (!block_task_start(SCOPE_SAMPLES, print_scope)) {  // обратный вызов функции
            // захват не начат — вернуть 115 200 бит/с
            platform_uart_baud_set(PLATFORM_UART0, UART_BAUD);
            platform_uart_baud_set(PLATFORM_UART1, UART_BAUD);
            printf("error: adc busy\n"); //ошибка
            return; //ранний выход с ошибкой
        }    

        // передача UART0 → UART1 с функцией print_scope_rx 
        bool started = uart_task_start(PLATFORM_UART0, PLATFORM_UART1, (const uint8_t *)command->argv[1], strlen(command->argv[1]), print_scope_rx);
        if (!started) {
            // захват не начат — вернуть 115 200 бит/с
            platform_uart_baud_set(PLATFORM_UART0, UART_BAUD);
            platform_uart_baud_set(PLATFORM_UART1, UART_BAUD);
            printf("error: uart is busy\n"); //ошибка
            return; //ранний выход с ошибкой
        }
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage scope <baud> <text>\n"); //ошибка
    }
}
/// TASK 3.3.5 /// SCOPE-UART /// TASK 3.2.3 /// BLOCK-TASK /// END ///

/*
/// BLOCK-TASK /// START ///
// Печать задачи заполнения буфера (печать информации о буфере) (обратный вызов функции)
static void print_dma_cap(const uint16_t *samples, uint32_t count, uint32_t time_us) {
    // расчёт времени — count * 1000000 / PLATFORM_SAMPLE_RATE_HZ, в uint64_t;
    uint64_t expected_us = (uint64_t)count * 1000000 / PLATFORM_SAMPLE_RATE_HZ;

    // наименьший, наибольший код блока;
    uint16_t min_val = samples[0];
    uint16_t max_val = samples[0];
    for (uint32_t i = 1; i < count; i++) {
        if (samples[i] < min_val) min_val = samples[i];
        if (samples[i] > max_val) max_val = samples[i];
    }
    // средний код блока
    float mean_val = (float)(max_val + min_val) / 2.0f;

    // строка dma_cap: <N> samples in <мкс> us, expected <мкс> us, min <код> max <код> mean <код, 1 знак>
    printf("dma_cap: %u samples in %u us, expected %u us, min %u max %u mean %.1f\n",
           (unsigned)count,   (unsigned)time_us, (unsigned)expected_us,
           (unsigned)min_val, (unsigned)max_val, mean_val);
}

// Команда запускает захват с размером буфера <N> и сразу возвращает управление, ответ печатает функция, которую задача вызовет с готовым блоком.
static void cmd_dma_cap(const command_t *command) {
    // cmd_dma_cap(): аргумент не один или не число — error: usage dma_cap <N>
    // N = 0 или больше PLATFORM_BLOCK_MAX — error: N must be 1..8192
    // идёт телеметрия или задача не приняла захват — error: adc busy
    // иначе захват с функцией print_dma_cap, ответ придёт, когда блок будет готов

    // Идёт предыдущий таймер
    if (platform_adc_busy()) {          // АЦП занят
        printf("error: adc busy\n");    // Печать ошибки
        return;                         // Ранний выход
    }
    // Идёт телеметрия
    if (telemetry_task_get_state() == TELEMETRY_STATE_RUN) {
        printf("error: adc busy\n");    // Печать ошибки
        return;                         // Ранний выход
    }

    // Аргументы <N> обязательны
    if (command->argc != 2) {
        printf("error: usage dma_cap <N>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Период и кол-во отсчётов
    uint32_t count;         // Сюда возвращается число 0
    // Проверка на число и перевод строки в число
    bool isNumber = parse_u32(command->argv[0], &count);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // N = 0, N > PLATFORM_BLOCK_MAX
        if (count == 0 || count > PLATFORM_BLOCK_MAX) {
            printf("error: N must be 1..8192\n"); //ошибка
            return; //ранний выход с ошибкой
        }

        // иначе захват с функцией print_dma_cap, ответ придёт, когда блок будет готов
        if (!block_task_start(count, print_dma_cap)) {  // обратный вызов функции
            printf("error: adc busy\n"); //ошибка
        }    
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage dma_cap <N>\n"); //ошибка
    }
}
/// BLOCK-TASK /// END ///
*/

// Массив команд для декодирования COM-порта
const api_command_t api_commands[] = {
    // "имя команды"    , "описание команды (латиница!)"                    , функция-обратный вызов},  // Описание команды (кирилица!)
    {"info"             , "device passport [device, firmware, all]"         , cmd_info              },  // Паспорт устройства (2-й аргумент - паспорт проекта)
    {"uptime"           , "time since reset"                                , cmd_uptime            },  // Печатает монотонное время прибора, в миллисекундах
    {"led_enable"       , "enable led (on)"                                 , cmd_led_enable        },  // Включить светодиод (горит)
    {"led_disable"      , "disable led (off)"                               , cmd_led_disable       },  // Выключить светодиод (потух)
    {"led_blink"        , "make led blink (period in ms)"                   , cmd_led_blink         },  // Моргание светодиода (моргает)
    {"led_period"       , "set period blink in ms: led_period (ms)"         , cmd_led_period        },  // Установить период светодиода в милисекундах (ms)
    {"button"           , "button status and count of presses"              , cmd_button            },  // Состояние кнопки и число нажатий
    {"pi_start"         , "start calculate pi: pi_start [terms]"            , cmd_pi_start          },  // Старт вычисления  π 
    {"pi"               , "print pi and time calc in ms"                    , cmd_pi                },  // Печатает значение π и время расчёта в миллисекундах
    {"profiling"        , "print all stopwatches [id_stopwatch]"            , cmd_profiling         },  // Выводит результаты всех заведённых секундомеров с момента сброса [Выбранного секундомера]
    {"profiling_reset"  , "reset all stopwatches [id_stopwatch]"            , cmd_profiling_reset   },  // Сбрасывает результаты всех секундомеров [Выбранного секундомера]
    {"edge"             , "rise and fall of the RC line: edge pp|od"        , cmd_edge              },  // Устанавливает линию через Двухтактный драйвер (pp) или Открытый сток (od). Параметр 2 обязателен [pp|od]
    { "loop"            , "UART0 loopback: loop internal|pins"              , cmd_loop              },  // Установить работу UART0 как петли (или нет петли) [internal|pins]
    { "echo"            , "text through UART0 and back: echo <text>"        , cmd_echo              },  // Запуск задачи через петлю, что ввели, то и вернуло в консоль
    { "link"            , "text from UART0 to UART1 and back: link <text>"  , cmd_link              },  // Передать текст от UART0 в UART1 и обратно
    { "baud_shift"      , "shift UART1 baud rate: baud_shift <percent>"     , cmd_baud_shift        },  // Сдвиг скорости передачи данных UART1 в бодах, параметр задаётся в процентах. Ограничение: [-50%..+50%]
    { "text"            , "32 characters from UART1 to UART0"               , cmd_text              },  // Передать 32 символа из UART1 в UART0 с заданными параметрами (тест передачи text_line)
    { "parity"          , "parity of UART0 and UART1: parity <rx> <tx>"     , cmd_parity            },  // Настройка четности, два аргумента: <rx>-UART0 <tx>-UART1 (none|even|odd)
    { "block"           , "64 bytes from UART1 to UART0: block irq|poll"    , cmd_block             },  // Передать 64 байта. от UART1 до UART0. irq - включает обработку переполнения буфера, poll - потеря байт при переполнении
    { "scope"           , "UART0 line on ADC: scope <baud> <text>"          , cmd_scope             },  // Команда запускает захват значений АЦП при передаче от UART0 до UART1. Два аргумента, скорость 9600..115200 и текст до четырёх символов
};

// Общее количество команд (вычисляется и сохраняется в константу)
const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);



