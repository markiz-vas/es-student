// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform.h"
// заголовочные файлы для stdio_init_all
// ради типов SDK, [getchar_timeout_us], [PICO_ERROR_TIMEOUT], NULL, uint
#include "pico/stdlib.h"
// заголовочные файлы для gpio_init
// заголовочные файлы для gpio_set_dir, gpio_put 
#include "hardware/gpio.h"
// заголовочные файлы интерфейса i2c
#include "hardware/i2c.h"

// стандартного ввода-вывода — тот же, что в любой программе на C
#include <stdio.h>
// ради memcpy()
#include <string.h>


// Pico W devices use a GPIO on the WIFI chip for the LED,
// so when building for Pico W, CYW43_WL_GPIO_LED_PIN will be defined // pico_w //
#if defined(CYW43_WL_GPIO_LED_PIN)
#include "pico/cyw43_arch.h"
#endif


// Вывод светодиода
#define LED_PIN 17
#define LED_PIN_2 21

// выводы модуля i2c0
#define I2C0_SDA_PIN 8
#define I2C0_SCL_PIN 9

// #define BUS_BAUD 100000
// #define I2C_TIMEOUT_US 30000
enum { 
    I2C_TIMEOUT_US  = 30000 ,   // 30 мс
    BUS_BAUD        = 100000    // 100 кГц.
    };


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

    // Initialisation GPIO
    gpio_init(LED_PIN_2);               // инициализируем пин светодиода
    gpio_set_dir(LED_PIN_2, GPIO_OUT);  // настраиваем пин светодиода на выход
}

// Инициализация, настраивает выводы под протокол i2c
static void f_i2c_init(void) {
    i2c_init(i2c0, BUS_BAUD);   //инициализирует аппаратный блок I2C0
    gpio_disable_pulls(I2C0_SDA_PIN);   
    gpio_set_function (I2C0_SDA_PIN, GPIO_FUNC_I2C);   // SDA
    gpio_disable_pulls(I2C0_SCL_PIN);
    gpio_set_function (I2C0_SCL_PIN, GPIO_FUNC_I2C);   // SCL

    /// ТЕОРИЯ ///
    // gpio_disable_pulls - отключает внутренние подтягивающие (pull-up) 
    //  и подтягивающие вниз (pull-down) резисторы на указанном выводе GPIO
    // gpio_set_function - назначает конкретную функцию (периферийный интерфейс) 
    //  конкретному выводу GPIO (General Purpose Input/Output)
}

// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void) {
    // обязательно для работы com-порта
    stdio_init_all();

    // Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
    f_led_init();

    // Инициализация, настраивает выводы под протокол i2c
    f_i2c_init();
}

// включить светодиод
void platform_led_set(bool on) {
    gpio_put(LED_PIN, on);
    
    // pico_w //   
    #if defined(CYW43_WL_GPIO_LED_PIN)
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
    #endif
}

// включен ли светодиод
bool platform_led_get(void) {
    return gpio_get(LED_PIN);
}

// возвращает номер пина
uint32_t platform_led_pin(void) {
    return LED_PIN;
}

// включить светодиод второй
void platform_led_2_set(bool on) {
    gpio_put(LED_PIN_2, on);
}


/// TASK 4.2.1 /// bme-read /// BEGIN ///
// Прочитать регистр или блок.
bool platform_bme_read(void *interface, uint8_t reg, uint8_t *buffer, size_t length) {
    // Структура с интерфейсом шины (bus.address)
    const platform_bme_bus_t *bus = interface;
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
    const platform_bme_bus_t *bus = interface;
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


/// TASK 4.2.4 /// bme-tm /// BEGIN ///

/// TASK 4.2.4 /// bme-tm /// END ///

