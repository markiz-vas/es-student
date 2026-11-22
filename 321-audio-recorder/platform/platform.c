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
static const uint32_t LED_PIN = 16;

// Вывод (вход) кнопки переключения режима работы светодиода
static const uint32_t BUTTON_SWITCH_PIN = 15;
// Вывод (вход) кнопки переключения частоты мигания светодиода
static const uint32_t BUTTON_PERIOD_PIN = 11;

// Список пинов кнопки (в дальнейшем обращение только к нему)
static uint32_t platform_buttons[BUTTONS_COUNT];


// вход АЦП: вывод GP26, канал 0
#define ADC_PIN 26
#define ADC_CHANNEL 0
// опорное напряжение АЦП на плате Pico и число уровней 12-разрядного кода
#define ADC_VREF_V 3.3f
#define ADC_LEVELS 4096

// встроенный датчик температуры — канал 4
#define ADC_TEMP_CHANNEL 4

// вывод, через резистор заряжающий конденсатор RC-цепи
#define CHARGE_PIN 22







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

// Инициализация, резистор заряжающий конденсатор RC-цепи
static void f_charge_init(void) {
    // Initialisation GPIO
    gpio_init(CHARGE_PIN);                 // инициализируем пин резистора
    gpio_set_dir(CHARGE_PIN, GPIO_OUT);    // настраиваем пин резистора на выход
    platform_charge_set(false);            // ставим напряжение 0 V
}


// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void) {
    // обязательно для работы com-порта
    stdio_init_all();

    // Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
    f_led_init();

    // настраиваем кнопку 0
    f_button_init(BUTTON_SWITCH, BUTTON_SWITCH_PIN);
    // настраиваем кнопку 1
    f_button_init(BUTTON_PERIOD, BUTTON_PERIOD_PIN);

    // Инициализация модуля adc (напряжение и температура
    f_adc_init();

    // Инициализация, резистор заряжающий конденсатор RC-цепи
    f_charge_init(); 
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

// возвращает номер пина led
uint32_t platform_led_pin(void) {
    return LED_PIN;
}



// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(platform_button_t btn){
    if (btn == BUTTONS_COUNT) return false; // Защита от неверного регистра
    return gpio_get(platform_buttons[btn]); // Значение регистра
}

// возвращает номер пина button
uint32_t platform_button_pin(platform_button_t btn) {
    if (btn == BUTTONS_COUNT) return 0; // Защита от неверного регистра
    return platform_buttons[btn];       // Номер пина
}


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

// включить/выключить питание резистра (3,3 В на GP22 или ноль)
void platform_charge_set(bool on) {
    gpio_put(CHARGE_PIN, on);
}

// возвращает номер пина ризистора
uint32_t platform_charge_pin(void) {
    return CHARGE_PIN;
}


/// TASK 3.2.1 /// blink_timer /// START ///
// Апаратный Таймер мигания светодиода
static repeating_timer_t blink_timer;   // таймер светодиода
static bool blink_running;              // мигание таймера запущено
static volatile bool blink_on;          // светодиод горит
static volatile uint32_t blink_toggles; // количество миганий от старта таймера


// обработчик будильника индикатора (Вызывает данную функцию прерывание)
static bool on_blink(repeating_timer_t *timer)
{
    blink_on = !blink_on;           // Флаг Погасили/Зажкли
  //gpio_put(LED_PIN, blink_on);    // Сменили напряжение на выходе светодиода
    platform_led_set(blink_on);     // Включить светодиод специальной функцией (моей)
    blink_toggles++;                // Увеличили счётчик количества переключений

    // true — вызвать снова через тот же период
    return true;
}

// индикатор: светодиод мигает по будильнику, независимо от суперцикла;
// false — период меньше 10 мс или больше 60 000 мс
bool platform_blink_start(uint32_t period_ms) {
    // Проверка на корректность периода
    if (period_ms < 10 || period_ms > 60000) return false;

    // Остановка предыдущего таймера, вне зависимости был ли он запущен, и гасим светодиод
    platform_blink_stop();  // Остановка таймера (без обработки количества морганий)
    blink_toggles = 0;      // Обнуление количество морганий светодиодов

    // Запуск нового таймера (с обработчиком по прерыванию "on_blink")
    // минус перед периодом — отсчитывать от начала прошлого вызова
    blink_running = add_repeating_timer_ms(-(int32_t)period_ms, on_blink, NULL, &blink_timer);
    return blink_running;
}

// гасит светодиод и возвращает число переключений с запуска
uint32_t platform_blink_stop(void) {
    if (blink_running) {                        // Если таймер запущен
        cancel_repeating_timer(&blink_timer);   // Отключить таймер
        blink_running = false;                  // Флаг работающего таймера
    }

    blink_on = false;           // Флаг "Светодиод выключен"
  //gpio_put(LED_PIN, 0);       // Снять с выхода напряжение
    platform_led_set(blink_on); // Выключить светодиод специальной функцией (моей)
    return blink_toggles;       // Количество морганий светодиода
}
/// TASK 3.2.1 /// blink_timer ///  END ///




/// TASK 3.2.2 /// capture_timer /// START ///
// кто сейчас работает с АЦП; меняют и функции, и обработчики прерываний
typedef enum {
    ADC_FREE,       // 0 - Порт свободен
    ADC_CAPTURE,    // 1 - Порт занят
} adc_user_t;

// Информация о состоянии (только для capture_timer, телеметрия эту фигню не трогает)
static volatile adc_user_t adc_user;

static repeating_timer_t capture_timer;                 // Таймер Захвата ADC_CHANNEL
static uint16_t capture_samples[PLATFORM_CAPTURE_MAX];  // Значения регистров по напряжению (это не вольты)
static uint32_t capture_times[PLATFORM_CAPTURE_MAX];    // Значение времени (time_32_us)
static uint32_t capture_count;                          // Количество захватов (задаётся)
static uint32_t capture_period_us;                      // Период захватов (задаётся)
static volatile uint32_t capture_index;                 // Текущий номер захвата
static volatile uint32_t capture_handler_us;            // Общее время, потраченное на захват

// обработчик будильника захвата: (вызывает функцию прерывание)
//  время и отсчёт, затем время своей работы
static bool on_capture(repeating_timer_t *timer) {
    uint32_t start_us = time_us_32();               // Запоминаем текущее время
    capture_times[capture_index] = start_us;        // Сохраняем текущее время
    capture_samples[capture_index] = adc_read();    // Сохраняем значение регистров (не напряжение)
    capture_index++;                                // Увеличиваем текущий номер захвата
    capture_handler_us += time_us_32() - start_us;  // Увеличиваем общее время обработки прерывания

    // Проверка на окончание обработки по таймеру. true - работа не закончена
    if (capture_index < capture_count) return true;

    // захват окончен: АЦП свободен, будильник снимается
    adc_user = ADC_FREE;    // АЦП свободен
    return false;           // Работа закончена
}

// занят ли АЦП захватом
bool platform_adc_busy(void) {
    // platform_adc_busy(): АЦП не свободен
    // проверка на занятость АЦП по флагу (ADC_CAPTURE - 1, ADC_FREE - 0)
    //return (adc_user == ADC_CAPTURE) ? true : false;
    return (bool)adc_user;
}


// захват count отсчётов GP26 по будильнику с периодом period_us;
// false — АЦП занят или count больше PLATFORM_CAPTURE_MAX
bool platform_capture_start(uint32_t count, uint32_t period_us) {
    // Проверка на условия старта таймера прерываний
    // АЦП не занят, количество отсчётов > 0 и < 2000, период больше 10
    if (adc_user != ADC_FREE || count == 0 || count > PLATFORM_CAPTURE_MAX || period_us < 10) return false; 

    adc_select_input(ADC_CHANNEL);  // Захват канала
    capture_count = count;          // Количество отсчётов таймера
    capture_period_us = period_us;  // Период таймера
    capture_index = 0;              // Обнуляем индекс записей
    capture_handler_us = 0;         // Обнуляем общее время прерываний
    adc_user = ADC_CAPTURE;         // Флаг "АЦП занят"

    // Запуск таймера
    if (!add_repeating_timer_us(-(int64_t)period_us, on_capture, NULL, &capture_timer)) {
        adc_user = ADC_FREE;    // таймер не запустился устанавливаем флаг "АЦП свободен"
        return false;           // Возвращаем ошибку запуска таймера
    }
    return true;    // Всё норм, таймер запущен, "АЦП занят"
}

// Проверка готовности захвата (захват запускали, и набраны все отсчёты)
bool platform_capture_done(void) {
    // platform_capture_done(): захват запускали, и набраны все отсчёты
    if (capture_index > 0 && capture_index == capture_count) return true;
    else return false;  // либо не запускали (capture_index == 0), либо не все отсчёты
}

// Вернуть значения отсчётов по будильнику
// итог захвата по будильнику: отсчёты, разброс интервалов
// и доля времени ядра внутри обработчика, в процентах
void platform_capture_get(platform_capture_t *capture) {
    // platform_capture_get(): адрес отсчётов, их число и период;
    // по разностям соседних времён — наименьший и наибольший интервал;
    // доля обработчика — его общее время в процентах от времени между первым и последним отсчётом;
    // у одного отсчёта интервалов нет, тогда всё это нули

    // Проверка на окончание отсчёта (если отсчёты не начинались или не закончены)
    if (!platform_capture_done()) return;   // ранний выход

    capture->samples    = capture_samples;      // адрес отсчётов
    capture->count      = capture_count;        // число отсчётов
    capture->period_us  = capture_period_us;    // период отсчётов

    if (capture_count == 1) {
        // у одного отсчёта интервалов нет, тогда всё это нули
        capture->min_interval_us = 0;
        capture->max_interval_us = 0;
        capture->handler_percent = 0;
    } else { // отсчётов больше одного
        // по разностям соседних времён — наименьший и наибольший интервал
        uint32_t us1 = capture_times[0];        // Начальное значение (нулевое)
        uint32_t us2 = capture_times[1];        // Текущее значение (первое)
        uint32_t min_interval = us2 - us1;      // Время между нулевым и первым значением
        uint32_t max_interval = min_interval;   // Время между нулевым и первым значением
        us1 = capture_times[1];                 // Начальное значение на предыдущем цикле (первое)

        // Цикл по времени (начиная со 2-го отсчёта)
        for (uint32_t i = 2; i < capture_count; i++) {
            // Текущее значение
            us2 = capture_times[i];
            // Находим минимальный интервал
            if (us2 - us1 < min_interval) min_interval = us2 - us1;
            // Находим максимальный интервал
            if (us2 - us1 > max_interval) max_interval = us2 - us1;
            // Предыдущее значение
            us1 = capture_times[i];
        }

        capture->min_interval_us = min_interval; // Минимальное  время одного отсчёта
        capture->max_interval_us = max_interval; // Максимальное время одного отсчёта

        // доля обработчика — его общее время в процентах от времени между первым и последним отсчётом
        capture->handler_percent = (float)capture_handler_us / (capture_times[capture_count - 1] - capture_times[0]) * 100.0f;
    } // Количество отсчётов больше 1
}
/// TASK 3.2.2 /// capture_timer /// END ///




