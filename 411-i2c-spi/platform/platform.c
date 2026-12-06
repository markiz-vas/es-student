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

// Pico W devices use a GPIO on the WIFI chip for the LED,
// so when building for Pico W, CYW43_WL_GPIO_LED_PIN will be defined // pico_w //
#if defined(CYW43_WL_GPIO_LED_PIN)
#include "pico/cyw43_arch.h"
#endif


// Вывод светодиода
#define LED_PIN 16

// выводы модуля i2c0
#define I2C0_SDA_PIN 8
#define I2C0_SCL_PIN 9

// Задайте в перечислении BUS_BAUD = 100000 и I2C_TIMEOUT_US = 10000
#define BUS_BAUD 100000
#define I2C_TIMEOUT_US 10000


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


// Инициализация, настраивает выводы под протокол i2c
static void f_i2c_init(void) {
    i2c_init(i2c0, BUS_BAUD);   //инициализирует аппаратный блок I2C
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
void platform_master_init(void) {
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


/// TASK 4.1.1 /// i2c /// BEGIN ///
// Запись регистра по I²C // Отправить один байт по протоколу i2c
bool platform_i2c_write(uint8_t address, uint8_t reg, uint8_t value) {
    // Данные
    const uint8_t bytes[] = {reg, value};
    // Запись данных (value) по интерфейсу I2C (false - генерация стоп-сигнала в конце передачи)
    return i2c_write_timeout_us(i2c0, address, bytes, sizeof(bytes), false, I2C_TIMEOUT_US) == sizeof(bytes);
    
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

    /// ТЕОРИЯ /// п.4.1.1 ///
    //  При записи номер регистра и значение уходят за одно обращение. 
    //  При чтении nostop = true оставляет шину занятой после передачи номера. 
    //  Следующий вызов начинает чтение с повторного START и заканчивает его через STOP
}

// Чтение регистра по I²C // Прочитать один байт по протоколу i2c
bool platform_i2c_read(uint8_t address, uint8_t reg, uint8_t *value) {
    // Проверка регистра
    if (i2c_write_timeout_us(i2c0, address, &reg, 1, true, I2C_TIMEOUT_US) != 1) {
        return false;
    }

    // Чтение данных (value) по интерфейсу I2C
    return i2c_read_timeout_us(i2c0, address, value, 1, false, I2C_TIMEOUT_US) == 1;

    /// ТЕОРИЯ /// п.4.1.1 ///
    //  При записи номер регистра и значение уходят за одно обращение. 
    //  При чтении nostop = true оставляет шину занятой после передачи номера. 
    //  Следующий вызов начинает чтение с повторного START и заканчивает его через STOP

    /// ТЕОРИЯ ///
    // Функция i2c_read_timeout_us в Raspberry Pi Pico — 
    //  это инструмент, который позволяет прочитать из I2C-устройства 
    //  заданное количество байтов с контролем времени ожидания.

    // int res = i2c_read_timeout_us(i2c_inst_t *i2c, uint8_t addr, uint8_t *dst, 
    //                               size_t len, bool nostop, uint timeout_us)
    // Параметры:
    //  i2c — указатель на экземпляр I2C-периферий (обычно i2c0 или i2c1).
    //  addr — 7-битный адрес устройства, с которого нужно считать данные.
    //  dst — указатель на буфер, куда будут записаны прочитанные данные.
    //  len — количество байтов, которое нужно прочитать.
    //  nostop — если true, мастер сохраняет контроль над шиной 
    //          после завершения передачи (не генерируется стоп-сигнал), 
    //          и следующая передача начнётся с перезапуска (Restart), 
    //          а не со старта (Start).
    //  timeout_us — максимальное время в микросекундах, 
    //              которое функция будет ждать завершения транзакции.
    //  res - Возвращаемое значение:
    //      Количество успешно прочитанных байтов.
    //      PICO_ERROR_GENERIC — если устройство с указанным адресом не откликнулось (не подтвердило адрес).
    //      PICO_ERROR_TIMEOUT — если произошёл таймаут.
}
/// TASK 4.1.1 /// i2c /// END ///

