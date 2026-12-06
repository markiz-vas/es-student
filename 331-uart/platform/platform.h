// platform.h // Модуль работы с железом (gpio_, stdio_)
//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>
// для работы с памятью и базовыми типами данных (NULL, size_t)
#include <stddef.h>

// Кнопки на плате и пины к которым они подключены (номера задаются в platform.c в init)
typedef enum {
    BUTTON_SWITCH,  // 0 кнопка переключения режима работы светодиода
    BUTTON_PERIOD,  // 1 кнопка переключения частоты мигания светодиода
    BUTTONS_COUNT,  // 2 - количество кнопок (автоинкремент при создании типа по умолчанию)
} platform_button_t;


// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void);

// включить светодиод
void platform_led_set(bool on);
// включен ли светодиод
bool platform_led_get(void);
// возвращает номер пина
uint32_t platform_led_pin(void);

// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(platform_button_t btn);
// возвращает номер пина
uint32_t platform_button_pin(platform_button_t btn);


/// TASK 3.1.1 /// voltage_read /// BEGIN ///
// напряжение на входе АЦП, выводе GP26, в вольтах
float platform_voltage_read(void);
// возвращает номер пина adc
uint32_t platform_adc_pin(void);
// возвращает номер канала adc
uint32_t platform_adc_channel(void);
// код АЦП в вольты; код может быть дробным, например средним
float platform_adc_volts(float code);


// температура кристалла по встроенному датчику, градусы Цельсия
float platform_temp_read(void);
// возвращает номер канала температуры
uint32_t platform_adc_temp_channel(void);
/// TASK 3.1.1 /// voltage_read /// END ///

/// TASK 3.3.1 /// line-mode edge_task /// BEGIN ///
// Информация о состоянии линии
// режим вывода GP22, который ведёт линию RC-цепи
typedef enum {
    PLATFORM_LINE_PUSH_PULL,    // Двухтактный драйвер (англ. push-pull)
    PLATFORM_LINE_OPEN_DRAIN,   // Открытый сток (англ. open drain)
} platform_line_mode_t;

// единица или ноль на линии; в режиме открытого стока единица —
// отпущенная линия, которую поднимает внутренняя подтяжка
void platform_line_set(platform_line_mode_t mode, bool high);
// возвращает номер пина линии RC-цепи
uint32_t platform_line_pin(void);
/// TASK 3.3.1 /// line-mode edge_task /// END ///


/// TASK 3.3.2 /// uart-task /// BEGIN ///
// С каким портом UART работаем
// модули UART: UART0 — GP0 (TX) и GP1 (RX), UART1 — GP8 (TX) и GP9 (RX)
typedef enum {
    PLATFORM_UART0, // 0 // UART0 — GP0 (TX) и GP1 (RX)
    PLATFORM_UART1, // 1 // UART1 — GP8 (TX) и GP9 (RX)
} platform_uart_t;

// признаки ошибок приёма, биты регистра UARTRSR
#define PLATFORM_UART_FE 0x1
#define PLATFORM_UART_PE 0x2
#define PLATFORM_UART_BE 0x4
#define PLATFORM_UART_OE 0x8
/// ТЕОРИЯ т3.3.4 ///
// FE, ошибка кадра, — на месте стоп-бита оказался ноль;
// PE, ошибка чётности, — число единиц не совпало с выбранной чётностью;
// BE, разрыв линии, — линия держала ноль дольше целого символа; в очередь при этом попадает один нулевой символ.
// OE, переполнение, в бите 11, относится не к символу. 
//  Он ставится, когда очередь приёма полна, а в сдвиговом регистре собран следующий символ. 
//  Этот символ теряется, очередь остаётся целой, а признак переполнения приходит с первым символом, 
//  который после этого удастся положить в очередь.

// true — петля LBE внутри UART0, выводы GP0 и GP1 модулю не отданы;
// false — петли нет, выводы отданы UART0
void platform_uart_loop_set(bool internal);

// очередь приёма пуста, признаки ошибок сброшены
void platform_uart_clear(platform_uart_t uart);

// кладёт байт в очередь передачи; false — очередь полна
bool platform_uart_put(platform_uart_t uart, uint8_t byte);

// передатчик ещё работает: байты в очереди или в сдвиговом регистре
bool platform_uart_busy(platform_uart_t uart);

// всё принятое с прошлой очистки, не больше size байтов
size_t platform_uart_read(platform_uart_t uart, uint8_t *data, size_t size);

// признаки ошибок приёма с прошлой очистки
uint32_t platform_uart_errors(platform_uart_t uart);
/// TASK 3.3.2 /// uart-task /// END ///


/// TASK 3.3.3 /// uart-task /// BEGIN ///
// Перечисляемый тип для смены скороскти и формата на работающем модуле
typedef enum {
    PLATFORM_PARITY_NONE,   // Нет 
    PLATFORM_PARITY_EVEN,   // Четный
    PLATFORM_PARITY_ODD,    // Нечетный
} platform_parity_t;

// Устанавливает скорость передачи
// возвращает скорость, которая получилась после округления делителя
uint32_t platform_uart_baud_set(platform_uart_t uart, uint32_t baud);

// Установить работу с битом четности
void platform_uart_parity_set(platform_uart_t uart, platform_parity_t parity);
/// TASK 3.3.3 /// uart-task /// END ///


/// TASK 3.3.4 /// uart-task /// BEGIN ///
// прерывание приёма UART0: принятые байты забирает обработчик
void platform_uart_rx_irq_set(bool on);
/// TASK 3.3.4 /// uart-task /// END ///



/// TASK 3.2.2 /// START ///
// занят ли АЦП захватом
bool platform_adc_busy(void);
/// TASK 3.2.2 /// END ///

/// TASK 3.2.3 /// BLOCK-TASK /// START /// TASK 3.3.5 ///
/// Теоирия п3.3.5 ///
//  АЦП RP2040 тратит на отсчёт 96 тактов clk_adc, 
//  при 48 МГц это 2 мкс и 500 000 отсчётов в секунду (т3.1.3). 
//  Бит на 115 200 бит/с длится 8,7 мкс, 
//  и на него придётся 500000/115200 ~ 4.3 отсчёта. 
//  На 9600 бит/с отсчётов на бит будет 52 отсчёта.

// частота отсчётов АЦП в блоке: предел модуля, 96 тактов clk_adc на отсчёт
#define PLATFORM_SAMPLE_RATE_HZ 500000
// размер буфера (block_samples)
// 8,2 мс линии: символ на 9600 бит/с длится 1 мс
#define PLATFORM_BLOCK_MAX 4096

// блок count отсчётов GP26 через DMA, о конце сообщает прерывание DMA;
// false — АЦП занят или count больше PLATFORM_BLOCK_MAX
bool platform_block_start(uint32_t count);

// Проверка готовности блока (захват запускали, и набраны все отсчёты)
bool platform_block_done(void);
// Ссылка на блок с результатами
const uint16_t *platform_block_samples(void);

// время захвата блока, от запуска АЦП до последнего отсчёта
uint32_t platform_block_time_us(void);
/// TASK 3.2.3 /// BLOCK-TASK /// END /// TASK 3.3.5 ///


