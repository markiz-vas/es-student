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
// заголовочный файл для прямого доступа к памяти (DMA)
#include "hardware/dma.h"
// заголовочный файл для сигнала прерывания (Interrupt Request)
#include "hardware/irq.h"
// заголовочный файл для делителя частоты clock_get_hz(clk_sys) (ШИМ, PWM)
#include "hardware/clocks.h"
// заголовочный файл для делителя частоты ШИМ (PWM)
#include "hardware/pwm.h"
// заголовочный файл сторожевого таймера
#include "hardware/watchdog.h"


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

// вывод тона, его меандр делает модуль ШИМ
#define TONE_PIN 20


// наибольший таймаут сторожевого таймера RP2040 (RP2040-E1)
#define WATCHDOG_MAX_MS 8388

// Параметры сторожевого таймера
static uint32_t watchdog_restarts;  // Количество перезапусков (сбросов)
static bool     watchdog_reset;     // Был ли перезапуск (сброс)

// Инициализация сторожевого таймера
static void f_watchdog_init(void) {
    // причина прошлого сброса; счётчик сбросов подряд хранит scratch-регистр 0, его не стирает сброс по сторожевому таймеру

    // Проверяем, был ли сброс по таймеру
    watchdog_reset = watchdog_enable_caused_reboot();
    // Обновляем регистр количества сбросов (watchdog_hw->scratch[0])
    if (watchdog_reset) {
        watchdog_hw->scratch[0]++;      // Сброс по сторожевому таймеру
    } else {
        watchdog_hw->scratch[0] = 0;    // Сброс при записи прошивки
    }

    // Количество сбросов у прошивки
    watchdog_restarts = watchdog_hw->scratch[0];

    // ТЕОРИЯ //
    // watchdog_enable_caused_reboot проверяет, 
    //  стала ли последняя перезагрузка следствием срабатывания 
    //  сторожевого таймера (watchdog), который был запущен функцией

    /// ТЕОРИЯ т3.2.9 ///
    //  Причину сброса таймер сам записывает в регистр REASON (раздел «4.7.6. List of Registers»). 
    //  Но одного REASON мало, потому что сторожевым таймером плату перезапускают и намеренно. 
    //  Так делает picotool после записи прошивки, хотя прибор при этом не зависал. 
    //  Поэтому в Pico SDK есть две функции.

    // watchdog_caused_reboot() проверяет только REASON и вернёт true даже после обычной записи прошивки.
    // watchdog_enable_caused_reboot() проверяет ещё и регистр SCRATCH4. 
    // Функция watchdog_enable() записывает туда условное число, а перезапуск от picotool записывает ноль. 
    //  Поэтому эта функция вернёт true, только если сработал таймер, который включила сама прошивка.
    // Регистры с SCRATCH4 по SCRATCH7 занимает SDK, а первые четыре свободны. 
    //  В них прошивка может оставить себе записку на время перезапуска без отключения питания, 
    //  например счётчик перезапусков или номер операции, на которой она остановилась. 
    //  Счётчик перезапусков защищает и от другой беды. 
    //  Если прибор зависает каждый раз в одном и том же месте, 
    //  сторожевой таймер будет перезапускать его снова и снова. 
    //  Увидев, что перезапусков подряд слишком много, 
    //  прошивка может перейти в безопасный режим, 
    //  например отключить часть функций и сообщить об отказе.
}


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

// Теория // Канал и его прерывание заводятся один раз, в конце platform_init(). 
// Поэтому on_block_done() должна быть описана в файле выше platform_init(), иначе компилятор её не найдёт.
// Инициализация блока обработчика прериывания DMA_IRQ_1
static void f_on_block_done_init(void);

// Теория // Канал и его прерывание заводятся один раз, в конце platform_init(). 
// Поэтому on_stream_buffer() должна быть описана в файле выше platform_init(), иначе компилятор её не найдёт.
// Инициализация блока обработчика прериывания DMA_IRQ_0
static void f_on_stream_buffer_init(void);

// Инициализация блока записи частоты
static void f_on_tone_init(void);




// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void) {
    // Проверка сторожевого таймера
    f_watchdog_init();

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

    // Инициализация, резистор заряжающий конденсатор RC-цепи
    f_charge_init(); 
    
    // Инициализация блока обработчика прериывания DMA_IRQ_1
    f_on_block_done_init();

    // Инициализация блока обработчика прериывания DMA_IRQ_0
    f_on_stream_buffer_init();

    // Инициализация блока записи частоты
    f_on_tone_init();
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
    ADC_CAPTURE,    // 1 - Порт занят (Захват)
    ADC_BLOCK,      // 2 - Порт занят (буфер, block)
    ADC_STREAM,     // 3 - Порт занят (идет поток stream)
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
    // return (adc_user == ADC_FREE) ? false : true;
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



/// TASK 3.2.3 /// block_timer /// START ///
// частота clk_adc, от неё делитель отсчитывает шаг
#define ADC_CLOCK_HZ 48000000.0f

static int block_channel;                           // Номер канала буфера
static uint16_t block_samples[PLATFORM_BLOCK_MAX];  // Размер буфера
static uint32_t block_start_us;                     // Время начала записи в буфер
static volatile uint32_t block_end_us;              // Время окончания записи в буфер
static volatile bool block_ready;                   // Флаг, что буфер заполнен

// АЦП в непрерывном режиме с шагом 44,1 кГц, буфер АЦП с запросом DMA на каждый отсчёт
// bits8 — модуль сам отбрасывает 4 младших разряда (true), или берёт 12 бит (false)
static void adc_free_running(bool bits8) {
    // Выбор канала
    adc_select_input(ADC_CHANNEL); 
    // включает буфер АЦП и запрос DMA
    adc_fifo_setup(true, true, 1, false, bits8);
    // Время запроса блока DMA (прямого доступа к памяти) [настройка тактовой частоты]
    //adc_set_clkdiv(48000000.0f / 44100 - 1);
    adc_set_clkdiv(ADC_CLOCK_HZ / PLATFORM_SAMPLE_RATE_HZ - 1); 

    /// ТЕОРИЯ т3.2.6 ///
    // Функция adc_fifo_setup() включает буфер АЦП и запрос DMA, 
    //  который выставляется, как только в буфере окажется хотя бы один отсчёт. 
    //  Канал берёт отсчёты из регистра FIFO модуля АЦП и раскладывает по массиву. 
    //  После adc_run(true) АЦП начинает снимать отсчёты, и через N шагов, 
    //  то есть через N / 44100 секунды, массив заполнен. Всё это время ядро свободно.

    /// ТЕОРИЯ п3.2.7д ///
    //  Последний аргумент adc_fifo_setup() включает поле SHIFT регистра FCS. 
    //  С ним АЦП кладёт в свой буфер не 12-битный код, а его старшие 8 бит
}

// АЦП обратно в режим отсчётов по команде
static void adc_one_shot(void) {
    adc_run(false);     // Стоп постоянного считывания напряжения
    adc_fifo_drain();   // Остановка считывания отсчётов из ригистра FIFO
    adc_fifo_setup(false, false, 0, false, false);
    adc_set_clkdiv(0);  // настраивает делитель тактовой частоты (отключение)
}

// обработчик прерывания DMA_IRQ_1: блок захвачен
static void on_block_done(void) {
    // подтверждает запрос на прерывание (IRQ), связанный с DMA_IRQ_1, 
    // и сбрасывает его как причину прерывания.
    dma_channel_acknowledge_irq1(block_channel);    
    block_end_us = time_us_32();    // Запомнили время окончания записи блока данных
    adc_one_shot();                 // АЦП обратно в режим отсчётов по команде
    block_ready = true;             // Флаг "Буфер заполнен"
    adc_user = ADC_FREE;            // Флаг "Порт свободен"
}

// Инициализация блока обработчика прериывания DMA_IRQ_1
static void f_on_block_done_init(void) {
    // канал блока сообщает о конце через DMA_IRQ_1
    block_channel = dma_claim_unused_channel(true);     // выдаёт свободный канал из двенадцати
    dma_channel_set_irq1_enabled(block_channel, true);  // включает или отключает генерацию прерывания через линию DMA_IRQ_1 для указанного канала DMA
    irq_set_exclusive_handler(DMA_IRQ_1, on_block_done);// Если было прерывание, вызвать функцию on_block_done
    irq_set_enabled(DMA_IRQ_1, true);                   // включает или отключает конкретное прерывание на выполняющемся ядре процессора
}

// блок count отсчётов GP26 через DMA, о конце сообщает прерывание DMA;
// false — АЦП занят или count больше PLATFORM_BLOCK_MAX
bool platform_block_start(uint32_t count) {
    // Проверка условий нормальной работы таймера через модуль DMA
    if (adc_user != ADC_FREE || count == 0 || count > PLATFORM_BLOCK_MAX) return false;
    // АЦП в непрерывном режиме с шагом 44,1 кГц, буфер АЦП с запросом DMA на каждый отсчёт
    adc_free_running(false); // передача по 16 бит (false)

    // 16-битные передачи из одного адреса в растущий, по запросу АЦП
    dma_channel_config cfg = dma_channel_get_default_config(block_channel); // Получаем инфу о канале
    channel_config_set_transfer_data_size(&cfg, DMA_SIZE_16); // Перекинуть блок размером 16 байт
    channel_config_set_read_increment(&cfg, false); // Адрес считывания постоянен (не меняется)
    channel_config_set_write_increment(&cfg, true); // Автоинкремент адреса для записи (заполнение буфера)
    channel_config_set_dreq(&cfg, DREQ_ADC);        // Настраивает источник сигнала запроса на передачу данных (TREQ)

    // Установка флагов
    block_ready = false;    // Блок записывается (или пустой)
    adc_user = ADC_BLOCK;   // Режим "Работа с буфером"

    // куда, откуда, сколько; true — запустить сразу
    // Настройка канала ДМА
    dma_channel_configure(block_channel, &cfg, block_samples, &adc_hw->fifo, count, true);
    block_start_us = time_us_32();  // Начало заполнения буфера
    adc_run(true);                  // Запустили постоянное считывание напряжения
    return true;    // Запуск таймера DMA без ошибок
}

// Проверка готовности блока (захват запускали, и набраны все отсчёты)
bool platform_block_done(void) {
    return block_ready;
}

// Ссылка на блок с результатами
const uint16_t *platform_block_samples(void) {
    return block_samples;
}

// время захвата блока, от запуска АЦП до последнего отсчёта
uint32_t platform_block_time_us(void) {
    return block_end_us - block_start_us;
}
/// TASK 3.2.3 /// block_timer /// END ///



/// TASK 3.2.4 /// stream_task /// START ///
// Два буфера, каждый на N отсчётов
// Буфер объявлен массивом байтов, потому что в 8-битном потоке в нём будет 1024 отсчёта по байту, 
//  а в 16-битном 512 по два. Атрибут aligned(4) кладёт его по адресу, кратному четырём, 
//  чтобы 16-битные передачи DMA попадали на границы слов.
static uint8_t stream_buffers[2][PLATFORM_STREAM_BYTES] __attribute__((aligned(4)));
static int     stream_channels[2];          // номера двух каналов DMA
static volatile bool stream_ready[2];       // буфер заполнен и ждёт отправки
static volatile uint32_t stream_overruns;   // сколько раз суперцикл не успел отправить буфер
static uint32_t stream_samples;             // Максимальное количество данных в потоке (по 16 bit или по 8 bit)
static uint32_t stream_next;                // какой буфер отправлять следующим [0 или 1]


// обработчик прерывания DMA_IRQ_0: канал заполнил свой буфер
static void on_stream_buffer(void) {
    // Двойная буферизация
    for (int i = 0; i < 2; i++) {
        // dma_channel_get_irq0_status отвечает, выставил ли канал с этим номером запрос. 
        // Контроллер DMA держит по биту на канал в регистре INTS0, и функция проверяет нужный бит.
        if (dma_channel_get_irq0_status(stream_channels[i])) {
            // dma_channel_acknowledge_irq0() сбрасывает этот бит. 
            //  Как и у таймера, без сброса ядро сразу после возврата снова вошло бы в обработчик.
            dma_channel_acknowledge_irq0(stream_channels[i]);

            // dma_channel_set_write_addr() записывает адрес начала буфера в регистр WRITE_ADDR канала. 
            //  Последний аргумент false означает, что запускать канал не нужно, это сделает цепочка. 
            //  Число передач перезаписывать тоже не нужно, канал сам берёт его заново при каждом запуске (раздел «2.5.1.2. Transfer Count»).
            // Адрес записи дошёл до конца буфера, вернуть его к началу
            dma_channel_set_write_addr(stream_channels[i], stream_buffers[i], false);

            // в следующий буфер уже идёт запись, а его ещё не отправили
            if (stream_ready[(i + 1) % 2])  // Проверка, что след. буфер готов к отправке
                stream_overruns++;          // Да - увеличиваем счётчик пропусков (будет перезатирание буфера)
            
            //отмечает, что буфер готов к отправке
            stream_ready[i] = true;
        }//if
    }//for
}

// Инициализация блока обработчика прериывания DMA_IRQ_0
static void f_on_stream_buffer_init(void) {
    // два канала потока сообщают о заполненном буфере через DMA_IRQ_0
    stream_channels[0] = dma_claim_unused_channel(true);    // выдаёт свободный канал из двенадцати
    stream_channels[1] = dma_claim_unused_channel(true);    // выдаёт свободный канал из двенадцати
    //dma_channel_set_irq1_enabled(stream_channels[0],true);// Прерывание каждого канала разрешает platform_stream_start(), здесь его не включайте.
    irq_set_exclusive_handler(DMA_IRQ_0, on_stream_buffer); // Если было прерывание, вызвать функцию on_stream_buffer
    irq_set_enabled(DMA_IRQ_0, true);                       // включает или отключает конкретное прерывание на выполняющемся ядре процессора
}

// Запустить поток: два буфера по PLATFORM_STREAM_BYTES байт по очереди; 
bool platform_stream_start(uint8_t bits) {
    // Прорерка на свободный АЦП и на блоки по 16 бит (п3.2.7д - по 8 бит)
    // Проверка условий нормальной работы потока через модуль DMA
    if ( adc_user != ADC_FREE || (bits != 16 && bits != 8) ) {
        return false;   // false — АЦП занят
    }

    // флаг 8-ми битовой записи (true - 8 bit, false - 16 bit)
    bool bits8 = (bits == 8);
    // Максимальное количество данных в потоке (по 16 bit или по 8 bit)
    stream_samples = PLATFORM_STREAM_BYTES * 8 / bits;
    // АЦП в непрерывном режиме с шагом 44,1 кГц, буфер АЦП с запросом DMA на каждый отсчёт
    adc_free_running(bits8);

    // канал i пишет в буфер i и по окончании запускает другой канал
    for (int i = 0; i < 2; i++)  {
        // номер следующего канала в цепочке
        int next_channel = stream_channels[(i + 1) % 2];

        // 16-битные передачи из одного адреса в растущий, по запросу АЦП
        dma_channel_config cfg = dma_channel_get_default_config(stream_channels[i]);  // Получаем инфу о канале
        if (bits8)  channel_config_set_transfer_data_size(&cfg, DMA_SIZE_8 ); // Перекинуть блок размером 8  байт
        else        channel_config_set_transfer_data_size(&cfg, DMA_SIZE_16); // Перекинуть блок размером 16 байт
        channel_config_set_read_increment(&cfg, false); // Адрес считывания постоянен (не меняется)
        channel_config_set_write_increment(&cfg, true); // Автоинкремент адреса для записи (заполнение буфера)
        channel_config_set_dreq(&cfg, DREQ_ADC);        // Настраивает источник сигнала запроса на передачу данных (TREQ)
        channel_config_set_chain_to(&cfg, next_channel);// по окончании запустить следующий канал (записывает номер след.канала в поле CHAIN_TO)

        // Настройка канала ДМА: // куда, откуда, сколько, false — пока не запускать
        dma_channel_configure(stream_channels[i], &cfg, stream_buffers[i], &adc_hw->fifo, stream_samples, false);
        // по окончании выставлять запрос DMA_IRQ_0
        dma_channel_set_irq0_enabled(stream_channels[i], true); //true — прерывание активируется (разрешает каналу выставлять запрос DMA_IRQ_0)
        // Блок записывается (или пустой)
        stream_ready[i] = false;

        /// ТЕОРИЯ т3.2.7 ///
        // Запрос разрешают в двух местах. 
        //  В модуле это делает dma_channel_set_irq0_enabled(), 
        //  в контроллере прерываний irq_set_enabled(). 
        //  Между ними irq_set_exclusive_handler() назначает обработчиком функцию on_dma(). 
        //  В файле она должна быть описана выше stream_start(), иначе компилятор её не найдёт.
    }

    // Служебные пометки (начальные значения)
    stream_overruns = 0;    // кол-во пропусков
    stream_next = 0;        // следующий канал
    adc_user = ADC_STREAM;  // порт ADC занят потоком

    // первый канал запускаем сами, дальше работает цепочка     
    dma_channel_start(stream_channels[stream_next]); //stream_channels[0]
    adc_run(true);  // Запустили постоянное считывание напряжения
    return true;    // Запуск потока DMA без ошибок
}

// Остановить поток
void platform_stream_stop(void) {
    // Проверка на задачу потока (stream-task)
    if (adc_user != ADC_STREAM) return; // Ранний выход

    // сначала остановить отсчёты, затем каналы и их прерывания
    adc_run(false);

    // RP2040-E13: передача, начатая до прерывания канала, завершается как обычная
    // и запускает канал из цепочки. Поэтому цепочка сначала разрывается: каждый
    // канал указывает сам на себя, иначе один из них останется взведённым
    for (int i = 0; i < 2; i++) {
        dma_channel_config cfg = dma_get_channel_config(stream_channels[i]);// Получаем инфу о канале
        channel_config_set_chain_to(&cfg, stream_channels[i]);              // по окончании запустить этот же канал
        dma_channel_set_config(stream_channels[i], &cfg, false);            // задаёт конфигурацию для конкретного канала DMA, false (по умолчанию) — настройка пройдёт, но старт передачи отложат
    }

    for (int i = 0; i < 2; i++) {
        dma_channel_set_irq0_enabled(stream_channels[i], false);// false — прерывание отключается
        dma_channel_abort(stream_channels[i]);                  // прерывает все ожидающие передачи (переводы данных) по заданному каналу DMA
        dma_channel_acknowledge_irq0(stream_channels[i]);       // подтверждает запрос прерывания (АСК) для указанного канала DMA и сбрасывает соответствующий флаг
    }

    adc_one_shot();         // АЦП обратно в режим отсчётов по команде
    adc_user = ADC_FREE;    // Флаг "АЦП свободен"
}

// следующий заполненный буфер по порядку или NULL, если он ещё не готов;
// samples — число отсчётов в буфере
const uint8_t *platform_stream_next(uint32_t *samples) {
    // буфер stream_next не готов — NULL
    if (!stream_ready[stream_next]) return NULL;

    // иначе число отсчётов в samples и адрес буфера
    if (samples) *samples = stream_samples; // Количество записей
    return stream_buffers[stream_next];     // Ссылка на следующий буфер
}

// буфер отправлен, его можно заполнять снова
void platform_stream_release(void) {
    // platform_stream_release(): снять отметку готовности с буфера stream_next,
    stream_ready[stream_next] = false;
    // stream_next — на другой буфер
    stream_next = (stream_next + 1) % 2;
}

// сколько раз DMA застал буфер неотправленным
uint32_t platform_stream_overruns(void) {
    return stream_overruns;
}

// Вернуть длинку кадра (количество записей)
uint32_t platform_stream_samples(void) {
    return stream_samples;
}

// отправляет байты в порт как есть, без замены \n на \r\n
void platform_write(const void *data, uint32_t bytes) {
    // false, false — без перевода строки в конце и без замены \n на \r\n
    stdio_put_string((const char *)data, (int)bytes, false, false);
    /// ТЕОРИЯ т.3.2.8 ///
    //  Двоичные данные отправляют функцией, которая байты не меняет. 
    //  В Pico SDK это stdio_put_string() с двумя дополнительными аргументами. 
    //  Первый false запрещает дописывать перевод строки в конце, 
    //  второй false запрещает замену 0A.
}
/// ТЕОРИЯ п.3.2.4 ///
//  Флаг готовности обработчик ставит, а суперцикл снимает, 
//  но каждый из них делает одну запись bool в память, а такая запись атомарна. 
//  Счётчик stream_overruns меняет только обработчик. 
//  Поэтому критическая секция здесь не нужна (т3.2.5).
/// TASK 3.2.4 /// stream_task /// END ///



/// TASK 3.2.5 /// TONE /// START ///
// Частота в 1 МГц
#define TONE_COUNT_HZ 1000000

// Вывод пина, где будет задаваться частота
static uint32_t slice;

// Инициализация блока записи частоты
static void f_on_tone_init(void) {
    // в platform_init(): GP20 отдан модулю ШИМ, делитель clk_sys / 1 МГц, порог 0, модуль включён
    // GP20 отдан блоку ШИМ
    gpio_set_function(TONE_PIN, GPIO_FUNC_PWM);
    slice = pwm_gpio_to_slice_num(TONE_PIN);

    // один отсчёт в микросекунду: 125 МГц / 125
    // Функция возвращает частоту в герцах
    // pwm_set_clkdiv(slice, 125.0f);

    // Функция clock_get_hz возвращает текущую частоту указанного тактового сигнала в герцах (Гц)

    // Функция pwm_set_clkdiv настраивает делитель частоты для тактового сигнала, 
    //  который используется счётчиком в модуле PWM (Pulse Width Modulation). 
    //  Проще говоря, она позволяет снизить частоту, на которой происходит подсчёт импульсов, 
    //  тем самым регулируя итоговую частоту генерируемого ШИМ-сигнала.
    uint32_t  sys_hz = clock_get_hz(clk_sys );
    pwm_set_clkdiv(slice, sys_hz / TONE_COUNT_HZ);

    // период 1000 мкс, вывод включён первые 250 мкс
    // pwm_set_wrap(slice, 1000-1);         
    // pwm_set_gpio_level(TONE_PIN, 250);
    // pwm_set_enabled(slice, true);   
    pwm_set_wrap(slice, 0);             // записывает TOP - верхнюю границу ШИМ
    pwm_set_gpio_level(TONE_PIN, 0);    // записывает порог CC того выхода, к которому подключён вывод
    pwm_set_enabled(slice, true);       // включает блок ШИМ

    // Счётчик блока считает от нуля до значения TOP и начинает снова. 
    // Пока счёт меньше порога CC, на выходе единица, дальше ноль. 
    // Период занимает TOP + 1 отсчётов, а коэффициент заполнения равен CC / (TOP + 1). 
    // Скорость счёта задаёт делитель системной частоты clk_sys, 
    // у него 8 бит целой части и 4 бита дробной.

    // Ядро только записывает TOP, CC и делитель, дальше блок работает сам, сколько угодно долго

    // Частота и точность заполнения связаны. 
    // При частоте clk_sys 125 МГц и делителе 1 счёт до 255 даёт ШИМ на 488 кГц с 256 ступенями заполнения. 
    // Счёт до 65 535 даёт 65 536 ступеней, но частоту всего 1,9 кГц. 
    // Чем выше частота ШИМ, тем грубее шаг коэффициента заполнения.

    // Новые TOP и CC блок применяет не сразу, а в конце текущего периода. 
    // Поэтому их можно менять в любой момент, и на выходе не появится обрезанный импульс. 
    // В Pico SDK настройка блока выглядит так.

    // Функция pwm_set_wrap() записывает TOP, 
    // а pwm_set_gpio_level() записывает порог CC того выхода, к которому подключён вывод.
}


// Установить частоту в Гц; // вне 20..20000 Гц — false
//  Параметр tone_hz -частота 
bool platform_tone_set(uint32_t tone_hz) {
    // platform_tone_set(): 0 — порог 0, на выводе ноль
    //     вне 20..20000 Гц — false
    //     период в микросекундах 1 000 000 / freq_hz, wrap — период минус 1,
    //     порог — половина периода
    
    // 0 — порог 0, на выводе ноль
    if (tone_hz == 0) {
        // pwm_set_wrap(slice, 0);
        pwm_set_gpio_level(TONE_PIN, 0);
        // pwm_set_enabled(slice, 0);
    } else {
        // Проверка на корректность частоты (20..20000 Гц)
        if (tone_hz < 20 || tone_hz > 20000) return false;
        
        // Период в мкс (us)
        uint32_t period_us = TONE_COUNT_HZ / tone_hz;
        // Отсчеты (wrap — период минус 1)
        uint32_t wrap_us = period_us - 1;
        // порог — половина периода
        uint32_t porog_us = period_us / 2;

        // период wrap_us мкс, вывод включён первые porog_us мкс
        pwm_set_wrap(slice, wrap_us);
        pwm_set_gpio_level(TONE_PIN, porog_us);
        pwm_set_enabled(slice, true);
    }//!=0

    return true; // Установка частоты без ошибок
}   

// возвращает номер пина ризистора 
uint32_t platform_tone_pin(void) {
    return TONE_PIN;
}
/// TASK 3.2.5 /// TONE /// END ///



/// TASK 3.2.6 /// WATCHDOG-TIMER /// START ///
// сторожевой таймер; false — таймаут больше 8388 мс или равен нулю
// Включить сторожевой таймер (мс, 10-3)
bool platform_watchdog_enable(uint32_t timeout_ms) {
    if (timeout_ms == 0 || timeout_ms > WATCHDOG_MAX_MS) {
        return false; // Недопустимые значения
    }

    // включает сторожевой таймер (watchdog)
    // true — не считать, пока ядро остановлено отладчиком
    // pause_on_debug = true, так как идёт отладка (если отладка, таймер на паузе)
    watchdog_enable(timeout_ms, true);
    return true; // Сторожевой таймер запущен корректно

    // ТЕОРИЯ //
    //  Предел 8388 мс задаёт ошибка кристалла RP2040-E1. 
    //  Счётчик сторожевого таймера убывает на два за тик, и SDK удваивает заданное значение. 
    //  Scratch-регистры с 4-го по 7-й занимает SDK, поэтому счётчику отдан нулевой
}

// Обновить счетчик сторожевого таймера
void platform_watchdog_feed(void) {
    watchdog_update(); // Покормили (feed) сторожевой таймер
}

// был ли последний сброс по сторожевому таймеру и сколько таких сбросов подряд
bool platform_watchdog_caused_reset(uint32_t *restarts) {
    if (restarts) *restarts = watchdog_restarts;    // Количество перезапусков (сбросов)
    return watchdog_reset;                          // Был ли перезапуск по сторожевому таймеру
}
/// TASK 3.2.6 /// WATCHDOG-TIMER /// END ///



