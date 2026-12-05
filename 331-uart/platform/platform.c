// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform.h"
// заголовочные файлы для stdio_init_all
// ради типов SDK, [getchar_timeout_us], [PICO_ERROR_TIMEOUT], NULL, uint
#include "pico/stdlib.h"
// заголовочные файлы для gpio_init
// заголовочные файлы для gpio_set_dir, gpio_put 
#include "hardware/gpio.h"
// заголовочный файл для считывания напряжения (ADC)
#include "hardware/adc.h"
// для интерфейса передачи данных (UART)
#include "hardware/uart.h"
// заголовочный файл для сигнала прерывания (Interrupt Request)
#include "hardware/irq.h"

// Pico W devices use a GPIO on the WIFI chip for the LED,
// so when building for Pico W, CYW43_WL_GPIO_LED_PIN will be defined // pico_w //
#if defined(CYW43_WL_GPIO_LED_PIN)
#include "pico/cyw43_arch.h"
#endif


// Вывод светодиода
#define LED_PIN 16

// Вывод (вход) кнопки переключения режима работы светодиода
#define BUTTON_SWITCH_PIN 15
// Вывод (вход) кнопки переключения частоты мигания светодиода
#define BUTTON_PERIOD_PIN 11

// Список пинов кнопки (в дальнейшем обращение только к нему)
static uint32_t platform_buttons[BUTTONS_COUNT];


/// TASK 3.1.1 /// voltage_read /// BEGIN ///
// вход АЦП: вывод GP26, канал 0
#define ADC_PIN 26
#define ADC_CHANNEL 0
// опорное напряжение АЦП на плате Pico и число уровней 12-разрядного кода
#define ADC_VREF_V 3.3f
#define ADC_LEVELS 4096

// встроенный датчик температуры — канал 4
#define ADC_TEMP_CHANNEL 4
/// TASK 3.1.1 /// voltage_read /// END ///


/// TASK 3.3.1 /// line-mode edge_task /// BEGIN ///
// вывод, который через резистор 1 кОм ведёт линию RC-цепи
#define LINE_PIN 22

// Информация о состоянии линии (режим вывода GP22, который ведёт линию RC-цепи)
static volatile platform_line_mode_t platform_line_mode;
/// TASK 3.3.1 /// line-mode edge_task /// END ///


/// TASK 3.3.2 /// uart-task /// BEGIN ///
// выводы модуля UART0
#define UART0_TX_PIN 0
#define UART0_RX_PIN 1

// выводы модуля UART1
#define UART1_TX_PIN 8
#define UART1_RX_PIN 9

// делитель, формат 8N1, очереди, включение модуля (скорость в бодах)
#define UART_BAUD 115200
/// TASK 3.3.3 /// uart-task /// END ///



// Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
static void f_led_init(void) {
    // Perform initialisation
    // For Pico W devices we need to initialise the driver etc // pico_w //
    #if defined(CYW43_WL_GPIO_LED_PIN)  
    int rc = cyw43_arch_init();         
    hard_assert(rc == PICO_OK);         
    #endif                              

    // Initialisation GPIO
    gpio_init(LED_PIN);                 // инициализируем пин светодиода
    gpio_set_dir(LED_PIN, GPIO_OUT);    // настраиваем пин светодиода на выход
}

// Запоминаем пин кнопки и настраиваем кнопку с питанием
static void f_button_init(platform_button_t btn, uint32_t btn_pin) {
    // Защита от неверного регистра
    if (btn == BUTTONS_COUNT) return;

    // Задаём пин для вывода кнопки
    platform_buttons[btn] = btn_pin;

    // Инициализация вывода     // отдать вывод модулю GPIO
    // Вывод работает на вход   // задать направление «вход»
    // Подключаем к подтягивающему регистру
    gpio_init   (platform_buttons[btn]);          // инициализируем пин кнопки
    gpio_set_dir(platform_buttons[btn], GPIO_IN); // настраиваем пин кнопки на вход
    gpio_pull_up(platform_buttons[btn]);          // подтягиваем кнопку к питанию

    // ТЕОРИЯ //
    // Пока кнопка не нажата, BUTTON_PIN ни к чему не подключён —
    // на нём нет ни нуля, ни единицы, и читаться будет случайный мусор.
    // Чтобы этого не было, внутри микроконтроллера есть подтягивающий резистор:
    // он мягко притягивает вывод к питанию, и незанятый вход читается как единица
}

// Инициализация модуля ads (напряжение и температура)
static void f_adc_init(void) {
    // Подключаем платформу (запуск АЦП)
    adc_init();                 // сбрасывает модуль и включает его. 
    adc_gpio_init(ADC_PIN);     // отдаёт вывод аналоговому входу. 

    // ТЕОРИЯ п.3.1.1 //
    //  adc_init() сбрасывает модуль и включает его. 
    //  adc_gpio_init() отдаёт вывод аналоговому входу. 
    //  Она отключает у вывода цифровую часть и подтяжки, 
    //  которые иначе исказили бы напряжение.

    // Подключаем встроенный датчик температуры
    adc_set_temp_sensor_enabled(true);  // включить питание датчика
}

// Инициализация линии edge
static void f_line_init(void) {
    gpio_init(LINE_PIN);    // Инициализация пина линии uart
    // Устанавливаем: Двухтактный драйвер, логическое состояние - СТОК (LOW)
    platform_line_set(PLATFORM_LINE_PUSH_PULL, false);
}

// Инициируем обработчик события (прерывание), если наступило переполнение очереди в UART
static void f_uart_irq_init(void);

// Инициализация вывода uart (UART0, UART1)
static void f_uart_init(void) {
    // делитель, формат 8N1, очереди, включение модуля
    uart_init(uart0, UART_BAUD); // uart0 - ссылка на UART0 в кристале
    // назначения конкретной аппаратной функции конкретному выводу (GPIO)
    gpio_set_function(UART0_TX_PIN, GPIO_FUNC_UART);    
    gpio_set_function(UART0_RX_PIN, GPIO_FUNC_UART); 
    // атомарно установить биты в 0 в аппаратном регистре UARTCR
    hw_clear_bits(&uart_get_hw(uart0)->cr, UART_UARTCR_LBE_BITS);

    // делитель, формат 8N1, очереди, включение модуля
    uart_init(uart1, UART_BAUD); // uart1 - ссылка на UART1 в кристале
    // назначения конкретной аппаратной функции конкретному выводу (GPIO)
    gpio_set_function(UART1_TX_PIN, GPIO_FUNC_UART);    
    gpio_set_function(UART1_RX_PIN, GPIO_FUNC_UART); 
    // атомарно установить биты в 0 в аппаратном регистре UARTCR
    hw_clear_bits(&uart_get_hw(uart1)->cr, UART_UARTCR_LBE_BITS);

    // Инициируем обработчик события (прерывание), если наступило переполнение очереди в UART
    f_uart_irq_init();

    // TASK 3.3.2 // loopUART0 // // true — петля LBE внутри UART0, выводы GP0 и GP1 модулю не отданы;
    // TASK 3.3.2 // loopUART0 // // false — петли нет, выводы отданы UART0
    // TASK 3.3.2 // loopUART0 // platform_uart_loop_set(false);  // функция не СДК

    // ТЕОРИЯ //
    // UART_UARTCR_LBE_BITS - макрос из SDK для Raspberry Pi Pico, 
    //  который представляет собой битовую маску для установки конкретного бита в регистре управления UART (UARTCR)
    // uart_get_hw - получить доступ к реальному аппаратному экземпляру UART
}



// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void)
{
    // обязательно для работы com-порта
    stdio_init_all();

    // Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
    f_led_init();

    // настраиваем кнопку 0
    f_button_init(BUTTON_SWITCH, BUTTON_SWITCH_PIN);
    // настраиваем кнопку 1
    f_button_init(BUTTON_PERIOD, BUTTON_PERIOD_PIN);

    // Инициализация модуля adc (напряжение и температура)
    f_adc_init();

    // Инициализация линии edge
    f_line_init();

    // Инициализация вывода uart (UART0, UART1)
    f_uart_init();
}

// включить светодиод
void platform_led_set(bool on){
    gpio_put(LED_PIN, on);
    
    // pico_w //   
    #if defined(CYW43_WL_GPIO_LED_PIN)
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, !on);
    #endif
}

// включен ли светодиод
bool platform_led_get(void){
    return gpio_get(LED_PIN);
}

// возвращает номер пина
uint32_t platform_led_pin(void) {
    return LED_PIN;
}



// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(platform_button_t btn){
    return gpio_get(platform_buttons[btn]);
}

// возвращает номер пина
uint32_t platform_button_pin(platform_button_t btn) {
    return platform_buttons[btn];
}


/// TASK 3.1.1 /// voltage_read /// BEGIN ///
// напряжение на входе АЦП, выводе GP26, в вольтах
// функция, которая снимает один отсчёт и переводит его в вольты
float platform_voltage_read(void) {
    // Выбирает канал
    adc_select_input(ADC_CHANNEL); 
    // Запускает преобразование, ждёт его конца и возвращает 12-разрядный код от 0 до 4095.
    // Код умножают на опорное напряжение и делят на число уровней.
    // Вычисляем напряжение
    return (float)(adc_read() * ADC_VREF_V / ADC_LEVELS);

    // ТЕОРИЯ 3.1.4 //
    // adc_read() - Прошивка даёт модулю команду снять отсчёт, АЦП 2 мкс преобразует напряжение, 
    //  прошивка дожидается флага готовности и читает результат. Именно так устроена функция adc_read() из Pico SDK.
    //  Цикл ожидания делает adc_read() блокирующим кодом, и вернуть управление функция не может, пока АЦП не закончит.
    //  Нарушает ли adc_read() требование быстро возвращать управление? 
    //  Нет, потому что ожидание короче почти любой итерации суперцикла. 
    //  Около двух микросекунд прибор потратит и на вывод одной строки в порт. 
    //  Поэтому одиночный отсчёт можно брать прямо в обработчике задачи.

    // ТЕОРИЯ 3.1.3 //
    //  Двенадцать разрядов дают 4096 (ADC_LEVELS) уровней. 
    //  При диапазоне 3,3В (ADC_VREF_V) соседние уровни отстоят на 3,3 / 4096, это около 0,8 мВ. 
    //  Значит ли это, что АЦП различает напряжения с точностью до 0,8 мВ? Нет. 
    //  Производитель измерил её для RP2040 и получил около 8,7 разряда (раздел «4.9.3. ADC ENOB»). 
    //  Это значит, что из двенадцати разрядов результата сведения о сигнале несут примерно девять. 
    //  Различимых уровней остаётся около четырёхсот, и шаг между ними ближе к 8 мВ, чем к 0,8 мВ. 
    //  Неровность уровней у RP2040 к тому же собрана в нескольких точках шкалы. 
    //  Около кодов 512, 1536, 2560 и 3584 шаг заметно отличается от остальных, 
    //  и производитель описывает это как известную ошибку кристалла (RP2040-E11).
}

// возвращает номер пина adc
uint32_t platform_adc_pin(void) {
    return ADC_PIN;
}

// возвращает номер канала adc
uint32_t platform_adc_channel(void) {
    return ADC_CHANNEL;
}

// код АЦП в вольты; код может быть дробным, например средним
float platform_adc_volts(float code) {
    // Функция перевода из содов АЦП в вольты
    return (float)(code * ADC_VREF_V / ADC_LEVELS);
}


// температура кристалла по встроенному датчику, градусы Цельсия
float platform_temp_read(void) {
    // Выбирает канал
    adc_select_input(ADC_TEMP_CHANNEL); 
    // Запускает преобразование, ждёт его конца и возвращает 12-разрядный код от 0 до 4095.
    // Код умножают на опорное напряжение и делят на число уровней.
    // Вычисляем напряжение
    float u = adc_read() * ADC_VREF_V / ADC_LEVELS;
    // Вычисление температуры
    return (float)(27.0f - (u - 0.706f) / 0.001721f);

    // ТЕОРИЯ 3.1.3 //
    // Пятый вход АЦП не связан ни с одним выводом. 
    // К нему подключён диод внутри кристалла, и напряжение на диоде зависит от температуры. 
    // При 27 °C оно около 0,706 В и падает примерно на 1,721 мВ на каждый градус. 
    // Температура вычисляется по формуле:
    // float t = 27.0f - (u - 0.706f) / 0.001721f;
    // u — напряжение на диоде в вольтах
}

// возвращает номер канала температуры
uint32_t platform_adc_temp_channel(void) {
    return ADC_TEMP_CHANNEL;
}
/// TASK 3.1.1 /// voltage_read /// END ///


/// TASK 3.3.1 /// line-mode edge_task /// BEGIN ///
// единица или ноль на линии; в режиме открытого стока единица —
// отпущенная линия, которую поднимает внутренняя подтяжка
void platform_line_set(platform_line_mode_t mode, bool high) {
    // Двухтактный драйвер    
    if (mode == PLATFORM_LINE_PUSH_PULL) {
        // драйвер включён и сам задаёт уровень
        gpio_disable_pulls(LINE_PIN);       // отключает внутренние подтягивающие (pull-up) и стягивающие (pull-down) резисторы
        gpio_put(LINE_PIN, high);           // устанавливает логическое состояние (HIGH или LOW) на одном конкретном GPIO-пине
        gpio_set_dir(LINE_PIN, GPIO_OUT);   // задаёт направление работы конкретного вывода (GPIO — General Purpose Input/Output)
        return; // Ранний выход
    }

    // открытый сток: в регистре выхода ноль, переключается только режим
    gpio_pull_up(LINE_PIN); // включает внутренний подтягивающий резистор (pull-up) на указанном выводе GPIO
    gpio_put(LINE_PIN, 0);  // отключаем напряжение (уровень LOW)
    gpio_set_dir(LINE_PIN, high ? GPIO_IN : GPIO_OUT); // Задаем работу вывода GPIO на вход (true) или на выход (false)

    /// ТЕОРИЯ п3.3.1 ///
    //  В двухтактном режиме подтяжка выключена, чтобы она не помогала драйверу. 
    //  В режиме открытого стока ноль стоит в регистре выхода всегда, а уровень задаёт направление. 
    //  Вывод на выход — замкнут нижний ключ, на линии ноль. 
    //  Вывод на вход — оба ключа разомкнуты, линию поднимает подтяжка.
}


// возвращает номер пина линии RC-цепи
uint32_t platform_line_pin(void) {
    return LINE_PIN;
}
/// TASK 3.3.1 /// line-mode edge_task /// END ///


/// TASK 3.3.4 /// uart-task /// BEGIN ///
// принятое обработчиком прерывания: блок длиннее очереди приёма
#define RX_BUFFER_SIZE 128

// Буфер байт на 128 позиций
static volatile uint8_t rx_buffer[RX_BUFFER_SIZE];
// Счётчик пришедших байт на вход буфера
static volatile uint32_t rx_count;
/// TASK 3.3.4 /// uart-task /// END ///


/// TASK 3.3.2 /// uart-task /// BEGIN ///
// возвращает экземпляр аппаратного UART-контроллера // функция, которая переводит имя модуля UART в указатель SDK
static uart_inst_t *uart_of(platform_uart_t uart) {
    // Работаем только с UART0 - петля, UART1 - выводы
    return uart == PLATFORM_UART0 ? uart0 : uart1;
}


// петля и выводы
// true — петля LBE внутри UART0, выводы GP0 и GP1 модулю не отданы;
// false — петли нет, выводы отданы UART0
void platform_uart_loop_set(bool internal) {
    // пока петля включена, выводы модулю не нужны, и им ставят пустую функцию GPIO_FUNC_NULL
    uint function = internal ? GPIO_FUNC_NULL : GPIO_FUNC_UART;
    gpio_set_function(UART0_TX_PIN, function);  // назначения конкретной аппаратной функции конкретному выводу (GPIO)
    gpio_set_function(UART0_RX_PIN, function);  // назначения конкретной аппаратной функции конкретному выводу (GPIO)

    // Проверка на петлю
    if (internal) { // петля
        // атомарно установить биты в 1 в аппаратном регистре UARTCR
        hw_set_bits(&uart_get_hw(uart0)->cr, UART_UARTCR_LBE_BITS);
    } else { // петли нет
        // атомарно установить биты в 0 в аппаратном регистре UARTCR
        hw_clear_bits(&uart_get_hw(uart0)->cr, UART_UARTCR_LBE_BITS);
    }
    // UART_UARTCR_LBE_BITS - макрос из SDK для Raspberry Pi Pico, 
    //  который представляет собой битовую маску для установки конкретного бита в регистре управления UART (UARTCR)
    // uart_get_hw - получить доступ к реальному аппаратному экземпляру UART
}

// очередь приёма пуста, признаки ошибок сброшены
void platform_uart_clear(platform_uart_t uart) {
    // возвращает экземпляр аппаратного UART-контроллера
    uart_inst_t *u = uart_of(uart);

    // uart_is_readable проверяет, есть ли в буфере приёма (RX FIFO) 
    //  UART-периферии микроконтроллера RP2040 какие-то данные
    while (uart_is_readable(u)) {
        (void)uart_get_hw(u)->dr; // выход, если данных нет
    }

    // запись в UARTECR сбрасывает признаки ошибок
    uart_get_hw(u)->rsr = 0;

    // для UART0 в конце rx_count = 0
    if (uart == PLATFORM_UART0) rx_count = 0;

    // Очистка, передача и приём. Регистры UARTRSR и UARTECR — один адрес, в SDK это поле rsr. 
    //  Чтение даёт накопленные признаки ошибок, запись сбрасывает их
}

// кладёт байт в очередь передачи; false — очередь полна
bool platform_uart_put(platform_uart_t uart, uint8_t byte) {
    // возвращает экземпляр аппаратного UART-контроллера
    uart_inst_t *u = uart_of(uart);

    // uart_is_writable проверяет, есть ли в буфере передатчика (TX FIFO) 
    //  место для новых данных
    if (!uart_is_writable(u)) return false; // нет места - выход

    // место в очереди есть, поэтому uart_putc_raw() не ждёт
    uart_putc_raw(u, byte); // отправляет один символ по UART
    return true;            // Символ отправлен
}

// передатчик ещё работает: байты в очереди или в сдвиговом регистре
bool platform_uart_busy(platform_uart_t uart) {
    // uart_get_hw - получить доступ к реальному аппаратному экземпляру UART
    return uart_get_hw(uart_of(uart))->fr & UART_UARTFR_BUSY_BITS;
    // UART_UARTFR_BUSY_BITS — это макрос, который определяет битовую маску для проверки состояния бита BUSY 
}

// всё принятое с прошлой очистки, не больше size байтов
size_t platform_uart_read(platform_uart_t uart, uint8_t *data, size_t size) {
    // возвращает экземпляр аппаратного UART-контроллера
    uart_inst_t *u = uart_of(uart);
    size_t n = 0;

    // Проверка на наличие данных в буфере (буфер заполняется прерыванием)
    // для UART0 сначала rx_count байтов из rx_buffer,
    if (rx_count > 0 && uart == PLATFORM_UART0) {
        while (n < rx_count && n < size) {
            data[n] = rx_buffer[n]; // Копирование буфера
            n++;                    // так будет лучше
        }
    }
    // затем, как прежде, то, что осталось в очереди

    // uart_is_readable проверяет, есть ли в буфере приёма (RX FIFO) 
    //  UART-периферии микроконтроллера RP2040 какие-то данные
    while (uart_is_readable(u) && n < size) {
        // сначала data[n]; затем n++;
        // uart_get_hw - получить доступ к реальному аппаратному экземпляру UART
        data[n++] = uart_get_hw(u)->dr & 0xff;
    }

    return n;
}

// признаки ошибок приёма с прошлой очистки
uint32_t platform_uart_errors(platform_uart_t uart) {
    // uart_get_hw - получить доступ к реальному аппаратному экземпляру UART
    return uart_get_hw(uart_of(uart))->rsr & 0xf;
}

/// Теория п3.3.2 ///
// Цикл в platform_uart_clear() и platform_uart_read() не ждёт. 
//  Он кончается, как только очередь приёма опустела. 
//  Байт кладут в очередь, только если в ней есть место, 
//  флаг TXFF проверяет uart_is_writable(). 
//  Готовые функции uart_getc() и uart_puts() здесь не годятся. 
//  Первая ждёт символа и отбрасывает признаки ошибок, вторая ждёт места в очереди. 
//  Признаки каждого символа лежат в битах 11:8 регистра данных, 
//  но здесь их читают сразу за всю строку из UARTRSR.

//  BUSY нужен задаче, чтобы узнать конец передачи. 
//  TXFE становится единицей раньше, пока последний байт ещё идёт по линии
/// TASK 3.3.2 /// uart-task /// END ///


/// TASK 3.3.3 /// uart-task /// BEGIN ///
// Устанавливает скорость передачи
// возвращает скорость, которая получилась после округления делителя
uint32_t platform_uart_baud_set(platform_uart_t uart, uint32_t baud) {
    // Настроить скорость передачи данных (в бодах) по UART-порту
    return uart_set_baudrate(uart_of(uart), baud);

    /// ТЕОРИЯ п3.3.3 ///
    //  uart_set_baudrate() записывает делитель и возвращает скорость, которая из него получилась. 
    //  На 125 МГц делитель для 115 200 равен 67 + 52/64, и выходит 115 207 бит/с.
}

// Установить работу с битом четности
void platform_uart_parity_set(platform_uart_t uart, platform_parity_t parity) {
    // Встроенный тип - задаёт режим контроля чётности при передаче данных по UART
    static const uart_parity_t parities[] = {   
        UART_PARITY_NONE,   // чётность не используется (бит чётности добавляется как 0)
        UART_PARITY_EVEN,   // используется чётная чётность
        UART_PARITY_ODD,    // используется нечётная чётность
    };                                          

    // настраивает параметры формата данных для модуля UART
    // порт UART, 8 данных, 1 стоп-бит, режим чётности // (данных может быть 5), (стоп-бит может быть 2)
    uart_set_format(uart_of(uart), 8, 1, parities[parity]); 

    /// ТЕОРИЯ п3.3.3 ///
    //  uart_set_format() записывает формат в UARTLCR_H. 
    //  Обе функции сами выключают модуль на 15 битов, пока меняют регистр. 
    //  Символы, пришедшие в это время, пропадут, поэтому скорость меняют, когда линия молчит.
}
/// TASK 3.3.3 /// uart-task /// END ///


/// TASK 3.3.4 /// uart-task /// BEGIN ///
// обработчик UART0_IRQ: забирает из очереди приёма всё, что там есть
static void on_uart0_rx(void) {
    // uart_is_readable проверяет, есть ли в буфере приёма (RX FIFO) 
    //  UART-периферии микроконтроллера RP2040 какие-то данные
    while (uart_is_readable(uart0)) {
        uint8_t byte = uart_get_hw(uart0)->dr & 0xff;
        // Заполняем буфер
        if (rx_count < RX_BUFFER_SIZE) {
            rx_buffer[rx_count++] = byte;
        }
    }
}

// Инициируем обработчик события (прерывание), если наступило переполнение очереди в UART
static void f_uart_irq_init(void) {
    // устанавливает эксклюзивный обработчик прерываний для указанного номера прерывания (IRQ)
    irq_set_exclusive_handler(UART0_IRQ, on_uart0_rx);
    // используется для включения или отключения конкретного прерывания
    irq_set_enabled(UART0_IRQ, true);

    /// ТЕОРИЯ /// п3.3.4 ///
    //  Прерывание UART у RP2040 одно на модуль, UART0_IRQ (т3.3.3). 
    //  В конец platform_init() добавьте назначение обработчика и включение прерывания в контроллере.
}

// прерывание приёма UART0: принятые байты забирает обработчик
void platform_uart_rx_irq_set(bool on) {
    // Настройка прерывания
    // прерывание по четырём байтам (32 бита) в очереди и по паузе на линии
    uart_set_irqs_enabled(uart0, on, false);

    // Аргументы:
    // uart         — указатель на экземпляр UART (например, uart0 или uart1).
    // rx_has_data  — если true, прерывание будет генерироваться при заполнении входного FIFO (Receive FIFO Buffer).
    // tx_needs_data— если true, прерывание будет генерироваться при опустошении выходного FIFO (Transmit FIFO Buffer).

    /// ТЕОРИЯ /// п.3.3.4 //
    //  uart_set_irqs_enabled() разрешает два прерывания приёма. 
    //  Первое срабатывает, когда в очереди набралось четыре байта. 
    //  Второе срабатывает по паузе на линии в 32 бита и забирает последние байты, если их меньше четырёх 
}
/// TASK 3.3.4 /// uart-task /// END ///
