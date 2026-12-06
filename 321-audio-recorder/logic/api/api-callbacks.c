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
// для вычисления квадрат.корня sqrtf
#include <math.h>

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
// заголовочный файл задачи телеметрии
#include "telemetry-task/telemetry-task.h"
// заголовочный файл задача захвата блока: запускает захват блока отсчётов через DMA
#include "block-task/block-task.h"
// заголовочный файл задача потока: забирает у platform заполненные буферы (двойная буферизация)
#include "stream-task/stream-task.h"
// заголовочный файл Модуль работы с железом (gpio_, stdio_, adc_, _repeating_timer)
#include "platform/platform.h"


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

/// LED-TASK /// START ///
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

/// BUTTON-TASK /// START ///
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
/// BUTTON-TASK /// END ///


/// TELEMETRY-TASK /// START ///
// Считываем напряжение с вывода GP26 Канал АЦП 0
static void cmd_get_voltage(const command_t *command) {
    // get_voltage, get_temp, tm_start: АЦП занят — error: adc busy
    if (platform_adc_busy()) {          // АЦП занят
        printf("error: adc busy\n");    // Печать ошибки
        return;                         // Ранний выход
    }
    // напряжение на GP26 у platform, ответ voltage: <напряжение> V
    printf("voltage: %.3f V\n", platform_voltage_read());
}

// Считываем температуру с Канала АЦП 4
static void cmd_get_temp(const command_t *command) {
    // get_voltage, get_temp, tm_start: АЦП занят — error: adc busy
    if (platform_adc_busy()) {          // АЦП занят
        printf("error: adc busy\n");    // Печать ошибки
        return;                         // Ранний выход
    }
    // температура у platform, ответ temp: <температура> C
    printf("temp: %.1f C\n", platform_temp_read());
}

// Запустить возврат телеметрии, период в милисекундах (ms) должен быть больше 10 ms
static void cmd_tm_start(const command_t *command) {
    // get_voltage, get_temp, tm_start: АЦП занят — error: adc busy
    if (platform_adc_busy()) {          // АЦП занят
        printf("error: adc busy\n");    // Печать ошибки
        return;                         // Ранний выход
    }

    // период телеметрии по умолчанию (милисекунды)
    #define TELEMETRY_DEFAULT_PERIOD_MS 100

    // Аргументов не больше 1
    if (command->argc > 2) {
        printf("error: usage tm_start [<period_ms>]\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Период светодиода (задаётся по умолчанию)
    uint32_t period_ms = TELEMETRY_DEFAULT_PERIOD_MS;   // Сюда возвращается число

    // Аргумент <period_ms> не обязателен, но если он есть то проверка его значения
    if (command->argc == 2) {
        // Проверка на число и перевод строки в число
        bool isNumber = parse_u32(command->argv[0], &period_ms);
        // Это число? или введена только команда (argc = 1)
        if (!isNumber) {
            // Второй аргумент должен быть числом (число больше нуля)
            printf("error: usage tm_start [<period_ms>]\n"); //ошибка
            //printf("error: usage led_period <period_ms> [%s]\n", command->argv[0]);
            return; //ранний выход с ошибкой
        }
    }//argc == 2

    // Запуск задачи с периодом (period_ms > 10)
    if (telemetry_task_start(period_ms)) {
        printf("telemetry: started, period %u ms\n", (unsigned)period_ms); //успех
    }else {
        printf("error: period_ms must be at least 10\n"); //ошибка
    }    
    
    // аргументов больше одного или аргумент не число — error: usage
    // период не принят задачей — error: period_ms must be at least 10
    // иначе ответ telemetry: started, period <период> ms
}

// Остановить возврат телеметрии
static void cmd_tm_stop(const command_t *command) {
    // остановить задачу 
    telemetry_task_stop();
    // ответ telemetry: stopped
    printf("telemetry: stopped\n");
}

// Остановить возврат телеметрии
static void cmd_charge_on(const command_t *command) {
    // charge_on: включить заряд, 
    platform_charge_set(true);
    // ответ charge: on
    printf("charge: on\n");
}

// Остановить возврат телеметрии
static void cmd_charge_off(const command_t *command) {
    // charge_off: выключить заряд, 
    platform_charge_set(false);
    // ответ charge: off
    printf("charge: off\n");
}
/// TELEMETRY-TASK /// START ///



/// REPEATING_TIMER BLINK /// START ///
// Запуск таймера моргания светодиода с периодом переключений <period_ms>
static void cmd_timer_blink_start(const command_t *command) {
    // cmd_timer_blink_start(): аргумент не один или не число — error: usage
    // platform не принял период — error: period_ms must be 10..60000
    // задачу светодиода — в состояние «выключен» (делает функция platform_blink_stop, которую запускает platform_blink_start)
    // ответ timer_blink: started, period <период> ms
    
    // Аргумент <period_ms> обязателен
    if (command->argc != 2) {
        printf("error: usage timer_blink_start <period_ms>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Период 
    uint32_t period_ms;   // Сюда возвращается число
    // Проверка на число и перевод строки в число
    bool isNumber = parse_u32(command->argv[0], &period_ms);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // Запустить таймер с периодом (period_ms от 10 до 60000 ms)
        if (platform_blink_start(period_ms)) {
            printf("timer_blink: started, period %u ms\n", (unsigned)period_ms);
        }else {
            printf("error: period_ms must be 10..60000\n"); //ошибка
        }    
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage timer_blink_start <period_ms>\n"); //ошибка
        //printf("error: usage timer_blink_start <period_ms> [%s]\n", command->argv[0]);
    }
}

// Остановка таймера моргания светодиода, возврат количества переключений
static void cmd_timer_blink_stop(const command_t *command) {
    // cmd_timer_blink_stop(): ответ timer_blink: stopped, <число> toggles

    // Останавливаем таймер и возвращаем количество переключений
    uint32_t blink_toggles = platform_blink_stop();
    // Вывод 
    printf("timer_blink: stopped, %u toggles\n", (unsigned)blink_toggles);
}
/// REPEATING_TIMER BLINK /// END ///

/// REPEATING_TIMER CAPTURE /// START ///
// Запуск таймера считывания напряжений, делает <count> подсчётов с интервалом <period_us>
static void cmd_cap_start(const command_t *command) {
    // cmd_cap_start(): аргументов не два или не числа — error: usage cap_start <N> <period_us>
    // N = 0, N > PLATFORM_CAPTURE_MAX или период меньше 10 мкс — error: N must be 1..2000, period_us at least 10
    // идёт телеметрия или platform не начал захват — error: adc busy
    // ответ capture: started, <N> samples, period <период> us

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

    // Аргументы <N> и <period_ms> обязательны
    if (command->argc != 3) {
        printf("error: usage cap_start <N> <period_us>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Период и кол-во отсчётов
    uint32_t count;         // Сюда возвращается число 0
    uint32_t period_us;     // Сюда возвращается число 1
    // Проверка на число и перевод строки в число
    bool isNumber0 = parse_u32(command->argv[0], &count);
    bool isNumber1 = parse_u32(command->argv[1], &period_us);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber0 && isNumber1) {
        // N = 0, N > PLATFORM_CAPTURE_MAX, или период меньше 10 мкс
        if (count == 0 || count > PLATFORM_CAPTURE_MAX || period_us < 10) {
            printf("error: N must be 1..2000, period_us at least 10\n"); //ошибка
            return; //ранний выход с ошибкой
        }

        // Запустить таймер с отсчётами
        if (platform_capture_start(count, period_us)) {
            printf("capture: started, %u samples, period %u us\n", (unsigned)count, (unsigned)period_us);
        }else {
            printf("error: adc busy\n"); //ошибка
        }    
    } else {
        // Второй и третий аргумент должен быть числом (число больше нуля)
        printf("error: usage cap_start <N> <period_us>\n"); //ошибка
    }
}

// Печать отсчётов напряжения (количество отсчётов, доля времени, значения регистров)
static void cmd_cap_dump(const command_t *command) {
    // cmd_cap_dump(): захвата не было — error: no capture
    if (!platform_capture_done()) {
        printf("error: no capture\n"); //ошибка
            return; //ранний выход с ошибкой
    }

    // Структура со значениями результатов отсчётов
    platform_capture_t capture;
    // Вернуть значения отсчётов по будильнику
    platform_capture_get(&capture);

    // строка capture: <N> samples, period <период> us, interval <мин>..<макс> us, handler <доля> %
    printf("capture: %u samples, period %u us, interval %u..%u us, handler %.1f %%\n", 
        (unsigned)capture.count, (unsigned)capture.period_us, 
        (unsigned)capture.min_interval_us, (unsigned)capture.max_interval_us, capture.handler_percent);

    // коды строками cap: по 16 (первая от 0 до 15)
    uint32_t start  = 0;
    uint32_t finish = (capture.count > 15) ? 15 : capture.count-1;
    // цикл по количеству отсчётов
    while (start < capture.count) {
        // Вывод 16 кодов в одной строке
        printf("cap: ");
        for (uint32_t i = start; i <= finish; i++) {
            printf("%u", (unsigned)capture.samples[i]);
            (i == finish) ? printf("\n") : printf(" ");
        }
        // Переход к следующим 16 кодам
        start  += 16;
        finish += 16;
        // Проверка финиша на максимум
        if (finish > capture.count-1) finish = capture.count-1;
    }// while
}
/// REPEATING_TIMER CAPTURE /// END ///


/// TASK 3.2.3 /// BLOCK-TASK /// START ///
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
/// TASK 3.2.3 /// BLOCK-TASK /// END ///

/// STREAM-TASK /// START ///
// период индикатора записи во время потока
#define STREAM_BLINK_PERIOD_MS 250
// Длина слова по умолчанию
#define STREAM_BITS_DEFAULT 16

// Запуск потока с двойной буферизацией. Длина слова 1 или 2 байта. Мигание светодиода 250 мс
static void cmd_stream_start(const command_t *command) {
    // cmd_stream_start(): больше одного аргумента, не число или не 8 и не 16 —
    //     error: usage stream_start [8|16]
    // идёт телеметрия или задача не начала поток — error: adc busy
    // ответ stream: started, 44100 Hz, <разрядность> bit
    // индикатор записи: мигание с периодом STREAM_BLINK_PERIOD_MS,
    //     задачу светодиода — в состояние «выключен»
    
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

    // Аргумент <bits> обязателен
    if (command->argc > 2) {
        printf("error: usage stream_start [8|16]\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Длина слова в битах 
    uint32_t bits = STREAM_BITS_DEFAULT;   // Сюда возвращается число
    // Проверка на число и перевод строки в число
    bool isNumber = true;
    // Если есть второй аргумент, то его проверка
    if (command->argc == 2) isNumber = parse_u32(command->argv[0], &bits);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // Запустить таймер с периодом (period_ms от 10 до 60000 ms)
        if (stream_task_start(bits)) {
            // Вывод подтверждения запуска
            printf("stream: started, 44100 Hz, %u bit\n", (unsigned)stream_task_get_bits());
            // задача светодиода — в состояние «выключен»
            led_task_set_state(LED_STATE_OFF);
            // Запуск моргания светодиода по таймеру
            platform_blink_start(STREAM_BLINK_PERIOD_MS);
        }else {
            printf("error: usage stream_start [8|16]\n"); //ошибка
        }    
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage stream_start [8|16]\n"); //ошибка
    }
}

// Остановка потока, возврат количества переданных кадров, данных (не байт), ошибок. мигание выключается
static void cmd_stream_stop(const command_t *command) {
    // cmd_stream_stop(): если поток идёт — остановить задачу и мигание;
    // ответ stream: stopped, <кадров> frames, <отсчётов> samples, <переполнений> overruns

    // Проверка, что поток не запущен (иначе ранний выход)
    if (stream_task_get_state() == STREAM_STATE_IDLE) return;

    // Остановить задачу потока
    stream_task_stop();
    // Остановить мигание
    platform_blink_stop();

    // Вывод 
    printf("stream: stopped, %u frames, %u samples, %u overruns\n", 
            (unsigned)stream_task_get_frames(), 
            (unsigned)stream_task_get_samples(), 
            (unsigned)stream_task_get_overruns());
}
/// STREAM-TASK /// END ///


/// GENERATE_TONE /// START ///
// Включает генерацию сигнала на заданной частоте (Гц), 0 - выключает ШИМ, <tone_hz> - [20..20000]
static void cmd_generate_tone(const command_t *command) {
    // cmd_generate_tone(): не один аргумент или не число — error: usage generate_tone <Hz>
    //     platform_tone_set() вернула false — error: Hz must be 0 or 20..20000
    //     0 — tone: off, иначе tone: <Hz> Hz
    
    // Аргумент <tone_hz> обязателен
    if (command->argc != 2) {
        printf("error: usage generate_tone <Hz>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Частота Генерации
    uint32_t tone_hz;         // Сюда возвращается число
    // Проверка на число и перевод строки в число
    bool isNumber = parse_u32(command->argv[0], &tone_hz);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // Запустить таймер с периодом (period_ms от 10 до 60000 ms)
        if (platform_tone_set(tone_hz)) {
            // Выключили ШИМ (PWM)
            if (tone_hz == 0) {
                printf("tone: off\n"); //Штатно    
            } else { // Генерация на заданной частоте, <tone_hz> - [20..20000]
                printf("tone: %u Hz\n", (unsigned)tone_hz); //Штатно    
            }
        }else {
            printf("error: Hz must be 0 or 20..20000\n"); //ошибка
        }    
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage generate_tone <Hz>\n"); //ошибка
    }
}
/// GENERATE_TONE /// END ///

/// TASK 3.2.6 /// WATCHDOG-TIMER /// START ///
// Отдать прибору команду "Зависнуть"
static void cmd_hang(const command_t *command) {
    // Информация о запуске вечного цикла (зависание)
    printf("hang: superloop stopped\n");

    // суперцикл больше не идёт, прерывания приходят как прежде
    while (1){}
}

// Запустиить сторожевой таймер, <timeout_ms> - время в мс, чтобы покормить таймер (0:8388] мс.
static void cmd_wdt_enable(const command_t *command) {
    // cmd_wdt_enable(): аргумент не один или не число — error: usage wdt_enable <timeout_ms>
    // platform не принял таймаут — error: timeout_ms must be 1..8388
    // ответ wdt: enabled, timeout <таймаут> ms
    
    // Аргумент <timeout_ms> обязателен
    if (command->argc != 2) {
        printf("error: usage wdt_enable <timeout_ms>\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // Время сторожевого таймера (мс, 10-3)
    uint32_t timeout_ms;         // Сюда возвращается число
    // Проверка на число и перевод строки в число
    bool isNumber = parse_u32(command->argv[0], &timeout_ms);

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // Запустить сторожевой таймер с периодом (timeout_ms от 1 до 8388 ms)
        if (platform_watchdog_enable(timeout_ms)) {
            printf("wdt: enabled, timeout %u ms\n", (unsigned)timeout_ms); //Штатно (запущен)
        }else {
            printf("error: timeout_ms must be 1..8388\n"); //ошибка
        }    
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage wdt_enable <timeout_ms>\n"); //ошибка
    }
}

// Был ли перезапуск прошивки (причина не важна) и сколько раз (restarts)
static void cmd_reset_reason(const command_t *command) {
    // cmd_reset_reason(): ответ reset: watchdog, restarts <число>
    // или reset: other, restarts <число>

    // Параметры сторожевого таймера
    uint32_t watchdog_restarts;  // Количество перезапусков (сбросов)
    bool     watchdog_reset;     // Был ли перезапуск (сброс)

    // был ли последний сброс по сторожевому таймеру и сколько таких сбросов подряд
    watchdog_reset = platform_watchdog_caused_reset(&watchdog_restarts);

    // был ли перезапуск по сторожевому таймеру
    if (watchdog_reset) {
        printf("reset: watchdog, restarts %u\n", (unsigned)watchdog_restarts);
    } else {
        printf("reset: other, restarts %u\n", (unsigned)watchdog_restarts);
    }
}
/// TASK 3.2.6 /// WATCHDOG-TIMER /// END ///



/// TASK 3.2.7 /// REC-AUDIO /// START ///
// Анализирует буфер и вычисляет: среднее и отклонение от среднего в кодах АЦП: среднеквадратичное и наибольшее
static void block_stats(const uint16_t *samples, uint32_t count, float *mean, float *rms, float *peak) {
    // Вычисление среднего значения
    uint32_t sum = 0;
    for (uint32_t i = 0; i < count; i++) sum += samples[i];
    int32_t center = (int32_t)(sum / count);            

    // Возврат среднего напряжения
    if (mean) *mean = (float)sum / count;               // Среднее значение в кодах АЦП (возврат)

    // Проверка, необходимо ли вычислять среднее отклонение? Хоть одно не NULL - вычисляем
    if (!rms && !peak) return; // Оба должны быть NULL
    
    // в целых числах: в float на 8192 отсчётах ядро считало бы в 24 раза дольше
    uint64_t squares = 0;   // Сумма 8192 кодов до 4095 помещается в 32 бита, а сумма квадратов отклонений — уже нет, поэтому она 64-битная.
    uint32_t largest = 0;
    for (uint32_t i = 0; i < count; i++) {
        int32_t deviation = (int32_t)samples[i] - center;       // отклонение от среднего
        uint32_t size = deviation < 0 ? -deviation : deviation; // модуль |deviation|
        squares += (uint64_t)(deviation * deviation);           // сумма квадратов
        if (size > largest) largest = size;                     // Наибольшее отклонение от среднего
    }

    // Возврат отклонения от среднего
    if (rms)  *rms  = sqrtf((float)squares / count);    // Среднеквадратичное отклонение
    if (peak) *peak = (float)largest;                   // Наибольшее отклонение
}


// Выводит среднее значение напряжения в вольтах (печать информации о буфере) (обратный вызов функции)
static void print_mic_bias(const uint16_t *samples, uint32_t count, uint32_t time_us) {
    // print_mic_bias(): среднее блока в вольтах, строка mic: bias <В, 3 знака> V
    // Среднее значение в кодах АЦП
    float mean;
    // Вычисление
    block_stats(samples, count, &mean, NULL, NULL);

    // Перевод значений АЦП в вольты
    float volt_mean = platform_adc_volts(mean);
    // Печать
    printf("mic: bias %.3f V\n", volt_mean);
}

// Выводит отклонение от среднего уровня + время (считается по количеству отсчётов) (печать информации о буфере) (обратный вызов функции)
static void print_mic_level(const uint16_t *samples, uint32_t count, uint32_t time_us) {
    // print_mic_level(): отклонения в милливольтах, окно — count * 1000 / 44100,
    //     строка mic: level <мВ, 1 знак> mV rms, peak <мВ, 1 знак> mV, <окно> ms

    // Отклонение от среднего и длительность (в подсчётах)
    float    rms  ; // среднеквадратичное
    float    peak ; // пиковое
    // Вычисление
    block_stats(samples, count, NULL, &rms, &peak);

    float volt_rms_mV  = platform_adc_volts(rms)  * 1000.0f;
    float volt_peak_mV = platform_adc_volts(peak) * 1000.0f;
    uint32_t time_ms = count * 1000 / 44100; // Время в мс
    // Печать
    printf("mic: level %.1f mV rms, peak %.1f mV, %u ms\n", volt_rms_mV, volt_peak_mV, (unsigned)time_ms);
}

static void cmd_mic_bias(const command_t *command) {
    // cmd_mic_bias(): захват 4410 отсчётов с функцией print_mic_bias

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

    // Вычисление числа отсчетов
    uint32_t count = 4410;

    // Снятие напряжений и печать - ответ придёт, когда блок будет готов
    if (!block_task_start(count, print_mic_bias)) {  // обратный вызов функции
        printf("error: adc busy\n"); //ошибка
    }    
}

static void cmd_mic_level(const command_t *command) {
    // cmd_mic_level(): больше одного аргумента или не число — error: usage mic_level [<ms>]
    //     отсчётов окна 0 или больше 8192 — error: ms must be 1..185,
    //     число отсчётов считать в uint64_t, аргумент может быть любым
    //     захват с функцией print_mic_level

    // Значение времени захвата по умолчанию (cmd == 1)
    #define MIC_DEFAULT_WINDOW_MS 100

    // Аргументы <N> обязательны
    if (command->argc > 2) {
        printf("error: usage mic_level [<ms>]\n"); //ошибка
        return; //ранний выход с ошибкой
    }

    // кол-во отсчётов (значение по умолчанию)
    uint32_t time_ms = MIC_DEFAULT_WINDOW_MS;         // Сюда возвращается число 0
    // Сюда возвращается результат проверки
    bool isNumber = true;

    // Проверка на второй аргумент (если есть, то считываем его)
    if (command->argc == 2) {
        // Проверка на число и перевод строки в число
        isNumber = parse_u32(command->argv[0], &time_ms);
    }

    // Вычисление числа отсчетов
    uint32_t count = time_ms * 44100 / 1000;

    // Это число? или введена только команда calc_pi (argc = 1)
    if (isNumber) {
        // N = 0, N > PLATFORM_BLOCK_MAX
        if (count == 0 || count > PLATFORM_BLOCK_MAX) {
            //printf("error: count must be 1..8192\n"); //ошибка
            printf("error: ms must be 1..185\n"); //ошибка
            return; //ранний выход с ошибкой
        }

        // Снятие откланения напряжений и печать - ответ придёт, когда блок будет готов
        if (!block_task_start(count, print_mic_level)) {  // обратный вызов функции
            printf("error: adc busy\n"); //ошибка
        }    
    } else {
        // Второй аргумент должен быть числом (число больше нуля)
        printf("error: usage mic_level [<ms>]\n"); //ошибка
    }
}
/// TASK 3.2.7 /// REC-AUDIO /// END ///




// Массив команд для декодирования COM-порта
const api_command_t api_commands[] = {
    // "имя команды"    , "описание команды (латиница!)"                        , функция-обратный вызов},  // Описание команды (кирилица!)
    {"info"             , "device passport [device, firmware, all]"             , cmd_info              },  // Паспорт устройства (2-й аргумент - паспорт проекта)
    {"uptime"           , "time since reset"                                    , cmd_uptime            },  // Печатает монотонное время прибора, в миллисекундах
    {"led_enable"       , "enable led (on)"                                     , cmd_led_enable        },  // Включить светодиод (горит)
    {"led_disable"      , "disable led (off)"                                   , cmd_led_disable       },  // Выключить светодиод (потух)
    {"led_blink"        , "make led blink (period in ms)"                       , cmd_led_blink         },  // Моргание светодиода (моргает)
    {"led_period"       , "set period blink in ms: led_period (ms)"             , cmd_led_period        },  // Установить период светодиода в милисекундах (ms)
    {"button"           , "button status and count of presses"                  , cmd_button            },  // Состояние кнопки и число нажатий
    {"pi_start"         , "start calculate pi: pi_start [terms]"                , cmd_pi_start          },  // Старт вычисления  π 
    {"pi"               , "print pi and time calc in ms"                        , cmd_pi                },  // Печатает значение π и время расчёта в миллисекундах
    {"profiling"        , "print all stopwatches [id_stopwatch]"                , cmd_profiling         },  // Выводит результаты всех заведённых секундомеров с момента сброса [Выбранного секундомера]
    {"profiling_reset"  , "reset all stopwatches [id_stopwatch]"                , cmd_profiling_reset   },  // Сбрасывает результаты всех секундомеров [Выбранного секундомера]
    {"get_voltage"      , "voltage on GP26, ADC input 0"                        , cmd_get_voltage       },  // Считываем напряжение с вывода GP26 Канал АЦП 0
    {"get_temp"         , "chip temperature, degrees Celsius"                   , cmd_get_temp          },  // Считываем температуру с Канала АЦП 4
    {"tm_start"         , "start telemetry [<period_ms>] > 10 ms"               , cmd_tm_start          },  // Запустить возврат телеметрии, период в милисекундах (ms) должен быть больше 10 ms
    {"tm_stop"          , "start telemetry"                                     , cmd_tm_stop           },  // Остановить возврат телеметрии
    {"charge_on"        , "turn on  the voltage to the resistor GP22"           , cmd_charge_on         },  // Начать заряжать конденсатор через резистр GP22
    {"charge_off"       , "turn off the voltage to the resistor GP22"           , cmd_charge_off        },  // Хватит заряжать конденсатор через резистр GP22
    {"timer_blink_start", "blink led by timer: timer_blink_start <period_ms>"   , cmd_timer_blink_start },  // Запуск таймера моргания светодиода с периодом переключений <period_ms>
    {"timer_blink_stop" , "stop timer blink, number of toggles"                 , cmd_timer_blink_stop  },  // Остановка таймера моргания светодиода, возврат количества переключений
    {"cap_start"        , "capture adc by timer: cap_start <count> <period_us>" , cmd_cap_start         },  // Запуск таймера считывания напряжений, делает <count> подсчётов с интервалом <period_us>
    {"cap_dump"         , "capture adc by timer: info by captures"              , cmd_cap_dump          },  // Печать отсчётов напряжения (количество отсчётов, доля времени, значения регистров)
    {"dma_cap"          , "block-task adc by timer and DMA: dma_cap <count>"    , cmd_dma_cap           },  // Команда запускает захват с размером буфера <N> и сразу возвращает управление, ответ печатает функция, которую задача вызовет с готовым блоком.
    {"stream_start"     , "start stream in usb by 2 bufers: stream_start [8|16]", cmd_stream_start      },  // Запуск потока с двойной буферизацией. Длина слова 1 или 2 байта. Мигание светодиода 250 мс
    {"stream_stop"      , "stop stream in usb by 2 bufers"                      , cmd_stream_stop       },  // Остановка потока, возврат количества переданных кадров, данных (не байт), ошибок. мигание выключается
    {"generate_tone"    , "generation of a signal at a specified frequency <Hz>", cmd_generate_tone     },  // Включает генерацию сигнала на заданной частоте (Гц), 0 - выключает ШИМ, <tone_hz> - [20..20000]
    {"hang"             , "Send the device the “Freeze” command"                , cmd_hang              },  // Отдать прибору команду "Зависнуть"
    {"wdt_enable"       , "Start the watchdog timer: wdt_enable <timeout_ms>"   , cmd_wdt_enable        },  // Запустиить сторожевой таймер, <timeout_ms> - время в мс, чтобы покормить таймер (0:8388] мс.
    {"reset_reason"     , "Was there a firmware restart? and count_restarts?"   , cmd_reset_reason      },  // Был ли перезапуск прошивки (причина не важна) и сколько раз (restarts)
    {"mic_bias"         , "microfone: Capture of 4410 samples and print mean V" , cmd_mic_bias          },  // Захват 4410 отсчётов напряжения с микрофона и вывод среднего значения в Вольтах
    {"mic_level"        , "microfone: Capture <time_ms> samples and print mV"   , cmd_mic_level         },  // Захвать продолжительностью <time_ms> отсчётов с микрофона и вывод отклонений от среднего в МилиВольтах. <time_ms> - [1..185], count - [44..8192]
};

// Общее количество команд (вычисляется и сохраняется в константу)
const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);



