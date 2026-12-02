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

// Инициализация линии uart
static void f_line_init(void) {
    gpio_init(LINE_PIN);    // Инициализация пина линии uart
    // Устанавливаем: Двухтактный драйвер, логическое состояние - СТОК (LOW)
    platform_line_set(PLATFORM_LINE_PUSH_PULL, false);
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

    // Инициализация линии uart
    f_line_init();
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

