// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform.h"
// заголовочные файлы для stdio_init_all
// ради типов SDK, [getchar_timeout_us], [PICO_ERROR_TIMEOUT], NULL, uint
#include "pico/stdlib.h"
// заголовочные файлы для gpio_init
// заголовочные файлы для gpio_set_dir, gpio_put 
#include "hardware/gpio.h"
// заголовочные файлы интерфейса spi
#include "hardware/spi.h"
// заголовочные файлы интерфейса i2c
#include "hardware/i2c.h"

// стандартного ввода-вывода — тот же, что в любой программе на C
#include <stdio.h>
// ради memcpy()
#include <string.h>






/// LED /// pico_w /// BEGIN ///
// Pico W devices use a GPIO on the WIFI chip for the LED,
// so when building for Pico W, CYW43_WL_GPIO_LED_PIN will be defined // pico_w //
#if defined(CYW43_WL_GPIO_LED_PIN)
#include "pico/cyw43_arch.h"
#endif
/// LED /// pico_w /// END ///



/// TASK 4.3.1 /// bme-display /// BEGIN ///
/// ILI9341 /// START ///
// выводы для дисплея ILI9341
#define PLATFORM_MISO_PIN 16
#define PLATFORM_CS_PIN 17
#define PLATFORM_SCK_PIN 18
#define PLATFORM_MOSI_PIN 19
#define PLATFORM_DC_PIN 20
#define PLATFORM_RESET_PIN 21
#define PLATFORM_BACKLIGHT_PIN 22
// частота 10МГц
#define PLATFORM_SPI_HZ 10000000

// Состояния Подтяжки выводов PLATFORM_GPIO 
typedef enum {
    PLATFORM_GPIO_PULL_DISABLE = 0, // Подтяжка не задана
    PLATFORM_GPIO_PULL_UP      = 1, // Подтяжка вверх задана
    PLATFORM_GPIO_PULL_DOWN    = 2, // Подтяжка вниз задана
} platform_gpio_pull_t;

// Структура для хранения данных о выводе gpio
typedef struct {
    uint pin;                   // Пин
    int dir;                    // Направление
    bool init_level;            // Уровень
    platform_gpio_pull_t pull;  // Подтяжка
} platform_gpio_t;

// Структура для управления значениями регистров прибора (gpio)
typedef struct {
    platform_gpio_t cs;         // Вывод cs         // Экран ILI9341
    platform_gpio_t dc;         // Вывод dc         // Экран ILI9341
    platform_gpio_t reset;      // Вывод reset      // Экран ILI9341
    platform_gpio_t backlight;  // Вывод backlight  // Экран ILI9341
    platform_gpio_t led;        // Вывод led        // Светодиод
} platform_t;

// Создаем и Заполняем нулями все значения структур
static pif_t pif = {0};
static platform_t platform = {0};

// Определение функций обратного вызова для gpio
static void platform_gpio_set(void *context, bool high);
static bool platform_gpio_get(void *context);

// Функция инициализаи вывода gpio
static bool platform_init_gpio(gpio_pif_t *gpio_pif,        // Сюда записываются функции записи и чтения
                               platform_gpio_t *gpio,       // Вся информация о выводе
                               uint pin,                    // номер пина
                               int dir,                     // Направление вывода (GPIO_OUT, GPIO_IN)
                               bool init_level,             // Уровень вывода (низкий или высокий)
                               platform_gpio_pull_t pull)   // Уровень подтяжки (Не задана, Вниз или Вверх)
{
    // Если номер пина нет на плате - выход с ошибкой
    if (pin >= NUM_BANK0_GPIOS)
        return false;

    // Сохраняем значения вывода в специальную структуру
    *gpio = (platform_gpio_t){
        .pin = pin,                 // Пин
        .dir = dir,                 // Направление
        .init_level = init_level,   // Уровень
        .pull = pull,               // Подтяжка
    };

    // Инициализация конкретного вывда (пин) GPIO
    gpio_init(pin);
    // Позволяет включить или отключить внутренние подтягивающие резисторы на линии GPIO
    // up — если true, включается внутренний подтягивающий резистор к высокому уровню (pull-up)
    // down — если true, включается внутренний подтягивающий резистор к низкому уровню (pull-down)
    gpio_set_pulls(pin, pull == PLATFORM_GPIO_PULL_UP, pull == PLATFORM_GPIO_PULL_DOWN);  
    
    // Если задана работа на вывод
    if (dir == GPIO_OUT)
        // Устанавливаем уровень вывода
        gpio_put(pin, init_level);
    // задаёт направление работы цифрового пина (IN или OUT)
    gpio_set_dir(pin, dir);

    // Заполняем структуру интерфейса gpio_pif_t
    gpio_pif->context = gpio;
    gpio_pif->get = platform_gpio_get;
    gpio_pif->set = platform_gpio_set;

    return true;
}

// Установить уровень (high) на выводе gpio по номеру пина
static void platform_gpio_set(void *context, bool high) {
    if (context == NULL)
        return;
    // Получаем номер пина
    const platform_gpio_t *gpio = context;
    gpio_put(gpio->pin, high);
}

// Считываем значение вывода gpio по номеру пина
static bool platform_gpio_get(void *context) {
    if (context == NULL)
        return false;       // Тут может быть ошибка, если мы примим низкий уровень за правильный ответ
    // Получаем номер пина
    const platform_gpio_t *gpio = context;
    return gpio_get(gpio->pin);
}

// Блокирующее ожидание времени в мс (10-3)
static void platform_delay_ms(void *context, uint32_t ms) {
    (void)context;
    sleep_ms(ms);
}

// Количество времени в ms, которые прошли с запуска системы
static uint64_t platform_now_ms(void *context) {
    (void)context;
    return time_us_64() / 1000u;
}

// Количество времени в ms, которые прошли с запуска системы
static uint64_t platform_now_us(void *context) {
    (void)context;
    return time_us_64();
}

// Вызов аппаратной функции чтения в буфер заданного количества из устройства (spi0 например)
static size_t platform_spi_read(void *context, uint8_t *buffer, size_t length) {
    // Считывам ответ из протокола, context = spi0 или spi1
    return (size_t)spi_read_blocking(context, 0x00, buffer, length);
}

// Вызов аппаратной функции записи буфера заданного размера в устройство (spi0 например)
static size_t platform_spi_write(void *context, const uint8_t *data, size_t size) {
    // Передача данных по протоколу, context = spi0 или spi1 (data например 0xD0)
    return (size_t)spi_write_blocking(context, data, size);
}


// Инициализация, настраивает выводы под протокол spi
static void f_spi_init(void) {
    // Инициализация протокола spi0
    spi_init(spi0, PLATFORM_SPI_HZ);
    // Настройка выводов пина GPIO на аппаратный интерфейс (периферию), переключает режим работы
    gpio_set_function(PLATFORM_MISO_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PLATFORM_SCK_PIN , GPIO_FUNC_SPI);
    gpio_set_function(PLATFORM_MOSI_PIN, GPIO_FUNC_SPI);
    // программно включает внутренний подтягивающий резистор к земле (к контакту GND) для указанного пина GPIO
    gpio_pull_down(PLATFORM_MISO_PIN);

    // Инициализация протокола spi (spi_pif_t)
    pif.spi.context = spi0;
    pif.spi.read    = platform_spi_read;
    pif.spi.write   = platform_spi_write;

    // Настройка (инициализация) выводов gpio
    //                 Функции       , инфа о выводе      , номер пина            , направление, уровень на выходе, подтяжка
    platform_init_gpio(&pif.cs       , &platform.cs       , PLATFORM_CS_PIN       , GPIO_OUT, true , PLATFORM_GPIO_PULL_DISABLE);
    platform_init_gpio(&pif.dc       , &platform.dc       , PLATFORM_DC_PIN       , GPIO_OUT, false, PLATFORM_GPIO_PULL_DISABLE);
    platform_init_gpio(&pif.reset    , &platform.reset    , PLATFORM_RESET_PIN    , GPIO_OUT, true , PLATFORM_GPIO_PULL_DISABLE);
    platform_init_gpio(&pif.backlight, &platform.backlight, PLATFORM_BACKLIGHT_PIN, GPIO_OUT, false, PLATFORM_GPIO_PULL_DISABLE);
}
/// TASK 4.3.1 /// bme-display /// END ///
/// ILI9341 /// END ///


/// TIME /// BEGIN ///
// Инициализая работы со временем
static void f_time_init(void) {
    // Блокирующее ожидание времени в мс (10-3)
    pif.time.delay_ms = platform_delay_ms;
    // Количество времени в ms, которые прошли с запуска системы
    pif.time.now_ms   = platform_now_ms;
    // Количество времени в us, которые прошли с запуска системы
    pif.time.now_us   = platform_now_us;
}
/// TIME /// END ///


/// LED /// BEGIN ///
// Вывод светодиода GPI0
#define LED_PIN 0

// Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
static void f_led_init(void) {
    // Perform initialisation
    // For Pico W devices we need to initialise the driver etc // pico_w //
    #if defined(CYW43_WL_GPIO_LED_PIN)  
    int rc = cyw43_arch_init();         
    hard_assert(rc == PICO_OK);         
    #endif                              

    // Initialisation GPIO
    // gpio_init(LED_PIN);                 // инициализируем пин светодиода
    // gpio_set_dir(LED_PIN, GPIO_OUT);    // настраиваем пин светодиода на выход

    // Настройка (инициализация) выводов gpio
    //                 Функции , инфа о выводе, номер пина, направление, уровень на выходе, подтяжка
    platform_init_gpio(&pif.led, &platform.led, LED_PIN , GPIO_OUT, false, PLATFORM_GPIO_PULL_DISABLE);
}

// включить светодиод
void platform_led_set(bool on) {
    // Напряму в регистр
    //gpio_put(LED_PIN, on);
    
    // pico_w //   
    #if defined(CYW43_WL_GPIO_LED_PIN)
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
    #endif

    // Установить значение уровня светодиода через интерфейс
    pif.led.set(pif.led.context, on);
}
/// LED /// END ///



/// BME280 /// START ///
/// TASK 4.2.1 /// bme-read /// BEGIN ///
// выводы модуля i2c0
#define I2C0_SDA_PIN 8
#define I2C0_SCL_PIN 9

// #define BUS_BAUD 100000
// #define I2C_TIMEOUT_US 30000
enum { 
    I2C_TIMEOUT_US  = 30000 ,   // 30 мс
    BUS_BAUD        = 100000    // 100 кГц.
};


// Прочитать регистр или блок.
// typedef bool (*i2c_pif_read_t) (void *context, uint8_t reg, uint8_t *buffer, size_t length);
bool platform_i2c_read(void *context, uint8_t reg, uint8_t *buffer, size_t length) {
    // Структура с интерфейсом шины (i2c_pif_t.address)
    const i2c_pif_t *i2c = context;
    // Расчет метки времени, которая будет через I2C_TIMEOUT_US
    absolute_time_t deadline = make_timeout_time_us(I2C_TIMEOUT_US);
    // Читаем регистр
    if (i2c_write_blocking_until(i2c->context, i2c->address, &reg, 1, true, deadline) != 1)
        return false;
    // Читаем данные в буфер
    return i2c_read_blocking_until(i2c->context, i2c->address, buffer, length, false, deadline) == (int)length;

    /// ТЕОРИЯ ///
    // make_timeout_time_us - рассчитать абсолютную метку времени 
    //  (в специальном формате absolute_time_t), 
    //  которая будет через заданное количество микросекунд от текущего момента.
    // make_timeout_time_us принимает один параметр — us (тип uint64_t), 
    //  который указывает, сколько микросекунд нужно добавить к текущему времени
    
    // i2c_write_blocking_until — позволяет отправить на ведомое устройство по шине I2C 
    //  блок-схему из нескольких байтов 
    //  и при этом заблокировать выполнение программы до определённого момента времени

    // int res = i2c_write_blocking_until(i2c_inst_t *i2c, uint8_t addr, 
    //                                  const uint8_t *src, size_t len, 
    //                                  bool nostop, absolute_time_t until);
    // Параметры:
    //  i2c — указатель на экземпляр I2C (обычно i2c0 или i2c1).
    //  addr — 7-битный адрес ведомого устройства на шине.
    //  src — указатель на буфер с данными для передачи.
    //  len — количество байтов в буфере src.
    //  nostop — если true, мастер не выпускает стоп-сигнал в конце передачи, 
    //      удерживая шину для следующей операции 
    //      (вместо этого будет отправлен повторный старт — Restart).
    //  until — абсолютное время, 
    //      до которого функция будет ждать завершения всей транзакции.
    //  res - Возвращаемое значение:
    //      Количество успешно переданных байтов.
    //      PICO_ERROR_GENERIC, если ведомое устройство не откликнулось на адрес (возможно, его нет на шине).
    //      PICO_ERROR_TIMEOUT, если истекло время ожидания.
}


// Записать данные (data) размером (size) в регистр (reg)
// typedef bool (*i2c_pif_write_t)(void *context, uint8_t reg, const uint8_t *data, size_t size);
bool platform_i2c_write(void *context, uint8_t reg, const uint8_t *data, size_t size) {
    // Структура с интерфейсом шины (i2c_pif_t.address)
    const i2c_pif_t *i2c = context;
    // Размер буфера (reg + 256)
    uint8_t bytes[257];
    // Размер для записи от 1 до 256
    if (size == 0 || size > sizeof bytes - 1) return false;

    // По нулевому адресу буфера находится номер регистра
    bytes[0] = reg;
    // копирует определённое количество байт из одной области памяти в другую
    memcpy(bytes + 1, data, size);

    // Запись по протоколу i2c, ограниченную по времени. true - весь буфер успешно передан
    return i2c_write_timeout_us(i2c->context, i2c->address, bytes, size + 1, false, I2C_TIMEOUT_US) == (int)(size + 1);

    /// ТЕОРИЯ ///                                
    // Функция i2c_write_timeout_us в Raspberry Pi Pico — 
    //  это инструмент для записи данных на устройство по интерфейсу I2C 
    //  с возможностью задать таймаут (ограничение по времени).
    // Важный нюанс: таймаут, заданный в timeout_us, делится на количество байтов (len), 
    //  и для каждого отдельного байта устанавливается свой таймаут. 
    //  Если передача какого-либо байта не укладывается в отведённое время, функция сразу вернёт ошибку.

    // int res = i2c_write_timeout_us(i2c_inst_t *i2c, uint8_t addr, uint8_t *src, 
    //                                size_t len, bool nostop, uint timeout_us);
    // Параметры:
    //  i2c — указатель на экземпляр I2C (обычно i2c0 или i2c1).
    //  addr — 7-битный адрес устройства, куда производится запись.
    //  src — указатель на данные, которые нужно отправить.
    //  len — длина данных в байтах.
    //  nostop — если true, мастер не генерирует стоп-сигнал в конце передачи, удерживая шину. 
    //      Следующий обмен начнётся с повторного старта (restart).
    //  timeout_us — максимальное время ожидания завершения транзакции в микросекундах.
    //  res - Возвращаемое значение:
    //      Количество успешно записанных байтов.
    //      PICO_ERROR_GENERIC — если адрес не был подтверждён (устройство отсутствует).
    //      PICO_ERROR_TIMEOUT — если произошёл таймаут.

    /// ТЕОРИЯ /// п4.1.1 ///
    //  При записи номер регистра и значение уходят за одно обращение. 
    //  При чтении nostop = true оставляет шину занятой после передачи номера. 
    //  Следующий вызов начинает чтение с повторного START и заканчивает его через STOP

    /// ТЕОРИЯ /// п4.2.2 ///
    //  Запись передаёт номер регистра и байты данных за одно обращение. 
}


// Инициализация, настраивает выводы под протокол i2c
static void f_i2c_init(uint8_t address) {
    i2c_init(i2c0, BUS_BAUD);   //инициализирует аппаратный блок I2C0
    gpio_disable_pulls(I2C0_SDA_PIN);   
    gpio_set_function (I2C0_SDA_PIN, GPIO_FUNC_I2C);   // SDA
    gpio_disable_pulls(I2C0_SCL_PIN);
    gpio_set_function (I2C0_SCL_PIN, GPIO_FUNC_I2C);   // SCL

    // Инициализация протокола i2c (i2c_pif_t)
    pif.i2c.address = address;              // Адрес Датчика
    pif.i2c.context = i2c0;                 // Протокол
    pif.i2c.read    = platform_i2c_read;    // функция чтения
    pif.i2c.write   = platform_i2c_write;   // Функция записи

    /// ТЕОРИЯ ///
    // gpio_disable_pulls - отключает внутренние подтягивающие (pull-up) 
    //  и подтягивающие вниз (pull-down) резисторы на указанном выводе GPIO
    // gpio_set_function - назначает конкретную функцию (периферийный интерфейс) 
    //  конкретному выводу GPIO (General Purpose Input/Output)
}

// Прочитать регистр или блок.
bool platform_bme_read(void *interface, uint8_t reg, uint8_t *buffer, size_t length) {
    // Структура с интерфейсом шины (bus.address)
    const interface_bus_t *bus = interface;
    // Расчет метки времени, которая будет через I2C_TIMEOUT_US
    absolute_time_t deadline = make_timeout_time_us(I2C_TIMEOUT_US);
    // Читаем регистр
    if (i2c_write_blocking_until(i2c0, bus->address, &reg, 1, true, deadline) != 1)
        return false;
    // Читаем данные в буфер
    return i2c_read_blocking_until(i2c0, bus->address, buffer, length, false, deadline) == (int)length;

    /// ТЕОРИЯ ///
    // make_timeout_time_us - рассчитать абсолютную метку времени 
    //  (в специальном формате absolute_time_t), 
    //  которая будет через заданное количество микросекунд от текущего момента.
    // make_timeout_time_us принимает один параметр — us (тип uint64_t), 
    //  который указывает, сколько микросекунд нужно добавить к текущему времени
    
    // i2c_write_blocking_until — позволяет отправить на ведомое устройство по шине I2C 
    //  блок-схему из нескольких байтов 
    //  и при этом заблокировать выполнение программы до определённого момента времени

    // int res = i2c_write_blocking_until(i2c_inst_t *i2c, uint8_t addr, 
    //                                  const uint8_t *src, size_t len, 
    //                                  bool nostop, absolute_time_t until);
    // Параметры:
    //  i2c — указатель на экземпляр I2C (обычно i2c0 или i2c1).
    //  addr — 7-битный адрес ведомого устройства на шине.
    //  src — указатель на буфер с данными для передачи.
    //  len — количество байтов в буфере src.
    //  nostop — если true, мастер не выпускает стоп-сигнал в конце передачи, 
    //      удерживая шину для следующей операции 
    //      (вместо этого будет отправлен повторный старт — Restart).
    //  until — абсолютное время, 
    //      до которого функция будет ждать завершения всей транзакции.
    //  res - Возвращаемое значение:
    //      Количество успешно переданных байтов.
    //      PICO_ERROR_GENERIC, если ведомое устройство не откликнулось на адрес (возможно, его нет на шине).
    //      PICO_ERROR_TIMEOUT, если истекло время ожидания.
}

// Вывести сообщение за ограниченное время.
void platform_bme_log(void *interface, const char *message) {
    (void)interface;    // не использует interface
    puts(message);      // puts() сама добавляет перевод строки
}
/// TASK 4.2.1 /// bme-read /// END ///

/// TASK 4.2.2 /// bme-write /// BEGIN ///
// Записать данные (data) размером (size) в регистр (reg)
bool platform_bme_write(void *interface, uint8_t reg, const uint8_t *data, size_t size) {
    // Структура с интерфейсом шины (bus.address)
    const interface_bus_t *bus = interface;
    // Размер буфера (reg + 256)
    uint8_t bytes[257];
    // Размер для записи от 1 до 256
    if (size == 0 || size > sizeof bytes - 1) return false;

    // По нулевому адресу буфера находится номер регистра
    bytes[0] = reg;
    // копирует определённое количество байт из одной области памяти в другую
    memcpy(bytes + 1, data, size);

    // Запись по протоколу i2c, ограниченную по времени. true - весь буфер успешно передан
    return i2c_write_timeout_us(i2c0, bus->address, bytes, size + 1, false, I2C_TIMEOUT_US) == (int)(size + 1);

    /// ТЕОРИЯ ///                                
    // Функция i2c_write_timeout_us в Raspberry Pi Pico — 
    //  это инструмент для записи данных на устройство по интерфейсу I2C 
    //  с возможностью задать таймаут (ограничение по времени).
    // Важный нюанс: таймаут, заданный в timeout_us, делится на количество байтов (len), 
    //  и для каждого отдельного байта устанавливается свой таймаут. 
    //  Если передача какого-либо байта не укладывается в отведённое время, функция сразу вернёт ошибку.

    // int res = i2c_write_timeout_us(i2c_inst_t *i2c, uint8_t addr, uint8_t *src, 
    //                                size_t len, bool nostop, uint timeout_us);
    // Параметры:
    //  i2c — указатель на экземпляр I2C (обычно i2c0 или i2c1).
    //  addr — 7-битный адрес устройства, куда производится запись.
    //  src — указатель на данные, которые нужно отправить.
    //  len — длина данных в байтах.
    //  nostop — если true, мастер не генерирует стоп-сигнал в конце передачи, удерживая шину. 
    //      Следующий обмен начнётся с повторного старта (restart).
    //  timeout_us — максимальное время ожидания завершения транзакции в микросекундах.
    //  res - Возвращаемое значение:
    //      Количество успешно записанных байтов.
    //      PICO_ERROR_GENERIC — если адрес не был подтверждён (устройство отсутствует).
    //      PICO_ERROR_TIMEOUT — если произошёл таймаут.

    /// ТЕОРИЯ /// п4.1.1 ///
    //  При записи номер регистра и значение уходят за одно обращение. 
    //  При чтении nostop = true оставляет шину занятой после передачи номера. 
    //  Следующий вызов начинает чтение с повторного START и заканчивает его через STOP

    /// ТЕОРИЯ /// п4.2.2 ///
    //  Запись передаёт номер регистра и байты данных за одно обращение. 
}

// Монотонные часы платформы в микросекундах
uint64_t platform_time_us(void *interface) {
    (void)interface;        // не использует interface
    return time_us_64();    // Возвращает монотонное время в микросекундах

    /// ТЕОРИЯ /// п4.2.2 ///
    //  Часы дают драйверу время в микросекундах, по ним он ограничивает ожидание.
}
/// TASK 4.2.2 /// bme-write /// END ///
/// BME280 /// END ///



// запускает стандартный ввод-вывод и настраивает выводы
// заполняет данные протокола pif
pif_t *platform_init(uint8_t address) {
    // Инициализация, настраивает выводы под протокол spi
    f_spi_init();

    // Инициализация, настраивает выводы под протокол i2c
    f_i2c_init(address);

    // Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
    f_led_init();

    // Инициализая работы со временем
    f_time_init();

    // обязательно для работы com-порта
    stdio_init_all();

    return &pif;

    /// ТЕОРИЯ /// п4.3.1 ///
    // НИХРЕНА В НЕЙ НЕТ. Догадываемся сами, что делают все эти функции, и как связаны драйвера, уровни и прочее. 
    // Ранее в теории этого почти не было. Тупо передираем код, не понимая, как он устроен. 
}
