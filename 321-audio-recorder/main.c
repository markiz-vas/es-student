// стандартного ввода-вывода — тот же, что в любой программе на C
#include <stdio.h>
// для работы со строками, strcmp()
#include <string.h>
// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"
// заголовочный файл задача светодиода: выключен, горит или мигает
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
// заголовочный файл для лога ошибок #include "logging\log.h"
#include "logging/log.h"
// заголовочный файл лога информации о приборе // заголовочный файл паспорта прошивки
#include "device/device.h"
// заголовочный файл паспорта прошивки
// #include "firmware/firmware.h"   // lib firmware
#include "firmware.h"               // firmware в корне проекта
// заголовочный файл модуля профилирования (время суперцикла)
#include "profiling/profiling.h"
// заголовочный файл протокола обмена текстовыми командами
#include "stdio-text-protocol/stdio-text-protocol.h"
// заголовочный файл протокола api
#include "api/api.h"
// заголовочные файлы для stdio_init_all
// ради типов SDK, [getchar_timeout_us], [PICO_ERROR_TIMEOUT], NULL, uint
// #include "pico/stdlib.h"


// TASK 2.3.1// dell memory, clock //
//memory// // заголовочный файл информации о памяти устройства #include "memory\memory.h"
//memory// #include "memory.h"
//clock// // // заголовочный файл модуля часов "clock\clock.h"
//clock// // #include "clock.h"

/// COMAND READER /// BEGEN ///
// Буфер и его длина (32 символа) (глобальная переменная)
//command.h// #define LINE_SIZE 32
//command.h// char line[LINE_SIZE];
//command.h// uint line_length = 0;

//button// // включаем светодиод и сообщаем новое состояние
//button// void cmd_enable(void) {
//button//     led_set(true);  // включить
//button//     LOG_INF("led %s\n", led_is_on() ? "on" : "off");
//button// }

//button// // выключаем светодиод и сообщаем новое состояние
//button// void cmd_disable(void) {
//button//     led_set(false); // погасить
//button//     LOG_INF("led %s\n", led_is_on() ? "on" : "off");
//button// }

//log// // печатаем строку журнала о версии прошивки
//log// void cmd_version(void) {
//log//     log_version();
//log// }

//memory// // Информация о внутреннем устройстве памяти устройства
//memory// void cmd_mem_info(void) {
//memory//     mem_info();
//memory// }

//memory// // Информация о динамической памяти устройства (RAM)
//memory// void cmd_fw_info(void){
//memory//     fw_info();
//memory// }

//memory// // Печатает в консоль информацию о структуре info_t (раскладка в памяти)
//memory// void cmd_dev_info(void){
//memory//     dev_info();
//memory// }

//memory// // Прибор читает память по числам, взятым из таблицы векторов (флеш-память)
//memory// void cmd_boot_info(void){
//memory//     boot_info();
//memory// }

//clock// // Модуль часов (инфо)
//clock// void cmd_clk_info(void){
//clock//     clk_info();
//clock// }

//clock// // Печатает монотонное время прибора, в миллисекундах
//clock// void cmd_uptime(void){
//clock//     uptime();
//clock// }


// Перечисляемый тип с секундомеров. 0 - суперцикл, [1 - STOPWATCH_QTY+1] - остальные
enum stopwatch_t {
    STOPWATCH_GLOBAL    = 0,  // global 
    STOPWATCH_LOOP      = 1,  // loop
    STOPWATCH_COMMAND   = 2,  // command
    STOPWATCH_LED       = 3,  // led
    STOPWATCH_BUTTON    = 4,  // button
    STOPWATCH_PI        = 5,  // pi
    STOPWATCH_TELEMETRY = 6,  // telemetry  
    STOPWATCH_BLOCK_TASK= 7,  // block_task
    STOPWATCH_STREAM    = 8,  // stream
};



int main()
{
    // подготовить стандартный ввод-вывод по каналам, включённым в CMake
    // pico_enable_stdio_usb (${PROJECT_NAME} 1) // CMakeLists.txt
    // pico_enable_stdio_uart(${PROJECT_NAME} 0) // CMakeLists.txt
    // запускает стандартный ввод-вывод и настраивает выводы (теперь только здесь) // platform.h //
    platform_init();

    // ТЕОРИЯ //
    // Обратите внимание, что канал включается целиком, в обе стороны сразу:
    // отдельно настраивать приём не нужно. Забыть можно любую из двух строк,
    // и обе ошибки выглядят одинаково неприятно — проект собирается, плата работает,
    // светодиод мигает, а терминал молчит.
    // Никакого сообщения об ошибке при этом не будет: сборке нечего сообщать,
    // ведь и print_f() на месте, и канал формально существует,
    // просто он не попал в образ или не был включён.

    // led-task //
    // Инициализация, настраивает вывод на выход, устанавливает состояние светодиода
    led_task_init();

    // Печатает, что за прибор перед вами и какая в нём прошивка
    LOG_INF("%s %s\n", FIRMWARE_NAME, FIRMWARE_VERSION);

    // button-task //
    // Инициализация, настраивает вывод на вход
    // Подаем на вход ссылку на функцию из led-task.h
    button_task_init(BUTTON_SWITCH, led_task_next_state , led_task_blink);
    button_task_init(BUTTON_PERIOD, led_task_next_period, NULL          );

    // pi-task //
    // Инициализация, задачи вычисления π
    pi_task_init();

    // telemetry-task //
    // Инициализация задачи телеметрии, привязка функций обратного вызова
    // Подаем на вход ссылку на функцию из api.h
    telemetry_task_init(api_print_telemetry);

    // profiling //
    // Создаём глобальный секундомер, запоминаем начальное показание часов для профилирования
    // profiling_global_init();
    profiling_stopwatch_init(STOPWATCH_GLOBAL       , "global"      ); // Используется для возврата значений (вычислений в нём нет)
    
    // profiling //
    // Создаём Секундомер по количеству STOPWATCH_QTY [1 - STOPWATCH_QTY+1] // profiling.h
    profiling_stopwatch_init(STOPWATCH_LOOP         , "loop"        ); 
    profiling_stopwatch_init(STOPWATCH_COMMAND      , "command"     ); 
    profiling_stopwatch_init(STOPWATCH_LED          , "led"         ); 
    profiling_stopwatch_init(STOPWATCH_BUTTON       , "button"      ); 
    profiling_stopwatch_init(STOPWATCH_PI           , "pi"          ); 
    profiling_stopwatch_init(STOPWATCH_TELEMETRY    , "telemetry"   );
    profiling_stopwatch_init(STOPWATCH_BLOCK_TASK   , "block_task"  );
    profiling_stopwatch_init(STOPWATCH_STREAM       , "stream"      );

    // text-protocol //
    // Инициализация протокола через usb
    stdio_text_protocol_init();
    
    // stream-task //
    // Инициализация протокола через usb (запуск потока)
    stream_task_init(api_send_frame);




    // Бесконечный цикл (Суперцикл) - это обязательное условие,
    // Так как все программы запускаются на Земле 1 раз
    while (1)
    {
        // profiling //
        // учитываем прошлую итерацию (суперцикл, global)
        // profiling_global_iteration();
        profiling_start(STOPWATCH_GLOBAL);
        // Замер от начала и до конца (loog)
        profiling_start(STOPWATCH_LOOP);


        // button-task //
        // Отработка задачи кнопки
        profiling_start(STOPWATCH_BUTTON);
        button_task_handle(BUTTON_SWITCH);
        button_task_handle(BUTTON_PERIOD);
        profiling_stop (STOPWATCH_BUTTON);

        // led-task //
        // Отработка задачи светодиода по состоянию
        profiling_start(STOPWATCH_LED);
        led_task_handle();
        profiling_stop (STOPWATCH_LED);

        // pi-task //
        // Отработка задачи вычисления π
        profiling_start(STOPWATCH_PI);
        pi_task_handle();
        profiling_stop (STOPWATCH_PI);

        // telemetry-task //
        // Отработка задачи телеметрии
        profiling_start(STOPWATCH_TELEMETRY);
        telemetry_task_handle();
        profiling_stop (STOPWATCH_TELEMETRY);

        // block-task //
        // Отработка задачи сохранение результатов буфера
        profiling_start(STOPWATCH_BLOCK_TASK);
        block_task_handle();
        profiling_stop(STOPWATCH_BLOCK_TASK);

        // stream-task //
        // Отработка задачи потока с двойной буферизацией
        profiling_start(STOPWATCH_STREAM);
        stream_task_handle();
        profiling_stop(STOPWATCH_STREAM);


        // ТЕОРИЯ //
        // Нулевое время ожидания превращает вызов в вопрос «есть ли что-нибудь для меня?»:
        // если символ в буфере есть, функция вернёт его код (int c),
        // если нет — вернёт PICO_ERROR_TIMEOUT и тут же передаст управление дальше
        // int c = getchar_timeout_us(0); // 0 мкс ожидания: забрать символ, только если он уже принят
        // if (c != PICO_ERROR_TIMEOUT) { print_f("got %c\n", (char)c); } // PICO_ERROR_TIMEOUT означает «символов не было»

        profiling_start(STOPWATCH_COMMAND);
        // Считываем строку на вход
        const command_t *command = stdio_text_protocol_handle();

        // принятая строка становится командой, команда — действием прибора
        if (command != NULL) {
            //DBG// // Печатает структуру команды (command != NULL)
            api_print_debug_command(command);

            // Обработка команды в api.h
            api_handle(command);
        }
        //if (command == NULL) continue;
        profiling_stop (STOPWATCH_COMMAND);

        // в суперцикле, после обработчиков всех задач
        // все задачи вернули управление — суперцикл жив
        platform_watchdog_feed(); // Обновление сторожевого таймера

        profiling_stop (STOPWATCH_LOOP);
    }// Суперцикл
}