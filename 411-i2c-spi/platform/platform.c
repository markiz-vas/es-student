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
// заголовочные файлы интерфейса spi
#include "hardware/spi.h"
// заголовочный файл мультизадачности (второго ядра)
#include "pico/multicore.h"
// заголовочные файлы интерфейса i2c для второго ядра
#include "pico/i2c_slave.h"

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
// выводы модуля i2c1
#define I2C1_SDA_PIN 6
#define I2C1_SCL_PIN 7

// Задайте в перечислении BUS_BAUD = 100000 и I2C_TIMEOUT_US = 10000
#define BUS_BAUD 100000
#define I2C_TIMEOUT_US 10000

// Добавьте в перечисление SPI_CS_HOLD_US = 2 mks
#define SPI_CS_HOLD_US 2
// выводы модуля spi
#define SPI0_SCK_PIN 2
#define SPI0_TX_PIN 3
#define SPI0_RX_PIN 4
#define SPI0_CSn_PIN 5
#define SPI1_SCK_PIN 10
#define SPI1_TX_PIN 11
#define SPI1_RX_PIN 12
#define SPI1_CSn_PIN 13
#define SPI0_RX_PIN_2 16

// добавьте константу SPI_SLAVE_CS = 13
#define SPI_SLAVE_CS 13

// Список пинов для протокола spi
static const uint spi_cs_pins[PLATFORM_SPI_CS_COUNT] = {SPI0_RX_PIN_2, SPI0_CSn_PIN};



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

    // // Initialisation GPIO
    // gpio_init(LED_PIN_2);                 // инициализируем пин светодиода
    // gpio_set_dir(LED_PIN_2, GPIO_OUT);    // настраиваем пин светодиода на выход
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

// Инициализация, настраивает выводы под протокол spi
static void f_spi_init(void) {
    // Инициализация пинов CSn
    for (uint cs = 0; cs < PLATFORM_SPI_CS_COUNT; cs++) {
        uint pin = spi_cs_pins[cs];     // Прочитали пин
        gpio_init(pin);                 // Инициализация пина
        gpio_put(pin, 1);               // Подали питание на пин
        gpio_set_dir(pin, GPIO_OUT);    // Пин работает на выход
    }

    spi_init(spi0, BUS_BAUD);   //инициализирует аппаратный блок SPI0
    spi_set_format(spi0, 8, SPI_CPOL_1, SPI_CPHA_1, SPI_MSB_FIRST); // Настройка протокола
    gpio_set_function(SPI0_SCK_PIN, GPIO_FUNC_SPI); // SCK  // 2
    gpio_set_function(SPI0_TX_PIN, GPIO_FUNC_SPI);  // MOSI // 3
    gpio_pull_down(SPI0_RX_PIN); // Свободный вход MISO подтянут к нулю
    // gpio_pull_down(4); // То же самое, но проверку этот блок не проходит. ИДИОТЫ
    gpio_set_function(SPI0_RX_PIN, GPIO_FUNC_SPI);  // MISO // 4

    /// ТЕОРИЯ ///
    // SPI — это синхронный полнодуплексный интерфейс.
    // spi_set_format - позволяет задать ключевые параметры, которые определяют формат передачи данных.
    //  канал вывода (spi0 - зарезервированная ссылка на 0-й канал spi)
    //  Количество бит данных за одну передачу (data_bits). Допустимый диапазон — от 4 до 16 бит. 
    //  Полярность тактового сигнала (cpol). Определяет, какой уровень сигнала на линии SSPCLKOUT считается активным (0 или 1). 
    //  Фаза тактового сигнала (cpha). Указывает, в какой момент цикла (по спаду или подъёму) происходит смена данных относительно фронта тактового сигнала. 
    //  Порядок отправки битов (order). Определяет, какой бит передаётся первым — старший (MSB) или младший (LSB).
}

// запускает стандартный ввод-вывод и настраивает выводы
void platform_master_init(void) {
    // обязательно для работы com-порта
    stdio_init_all();

    // Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
    f_led_init();

    // Инициализация, настраивает выводы под протокол i2c
    f_i2c_init();

    // Инициализация, настраивает выводы под протокол spi
    f_spi_init();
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


/// TASK 4.1.2 /// spi /// BEGIN ///
// Запись по протоколу spi
void platform_spi_write(uint8_t cs, uint8_t command, uint8_t value) {
    // Данные
    const uint8_t bytes[] = {command, value};
    // Отключаем пин CSn 
    gpio_put(spi_cs_pins[cs], 0);
    // Передача данных по протоколу 
    spi_write_blocking(spi0, bytes, sizeof(bytes));
    // создаёт задержку путём «пустого» ожидания (busy-wait)
    busy_wait_us_32(SPI_CS_HOLD_US);
    // Включить пин CSn
    gpio_put(spi_cs_pins[cs], 1);
}

// Чтение по протоколу spi
uint8_t platform_spi_read(uint8_t cs, uint8_t command, uint8_t pause_us) {
    // Сюда запишутся данные
    uint8_t value;
    // Отключаем пин CSn 
    gpio_put(spi_cs_pins[cs], 0);
    // Передача данных по протоколу (номер реестра 0xD0)
    spi_write_blocking(spi0, &command, 1);
    // Если есть ожидание - ждёмс
    if (pause_us != 0) busy_wait_us_32(pause_us);
    // Считывам ответ из протокола
    spi_read_blocking(spi0, 0x00, &value, 1);
    // создаёт задержку путём «пустого» ожидания (busy-wait)
    busy_wait_us_32(SPI_CS_HOLD_US);
    // Включить пин CSn
    gpio_put(spi_cs_pins[cs], 1);
    // Вернуть данные
    return value;
}

/// ТЕОРИЯ /// п4.1.2 ///
//  В режиме 3 линия SCK в покое высокая. При чтении ведущий держит CS низким, 
//  отправляет управляющий байт и выдаёт ещё восемь тактов для приёма ответа. 
//  Для BME280 пауза между байтами равна нулю. 

/// TASK 4.1.2 /// spi /// END ///


/// TASK 4.1.3 /// led-slave /// BEGIN ///
// Запускаем второе ядро и мультизадачность
void platform_start_core1(void (*entry)(void)) {
    // запускает код на втором ядре (core 1) микроконтроллера RP2040
    // entry - функция входа второго ядра
    multicore_launch_core1(entry);
}

// включить светодиод второй
void platform_led_2_set(bool on) {
    gpio_put(LED_PIN_2, on);
}

    // // Инициализация ведомого устройства
    // void platform_slave_init(void) {
    //     // Инициализация светодиода на ведомом устройстве
    //     gpio_init(LED_PIN_2);
    //     gpio_put(LED_PIN_2, 0);
    //     gpio_set_dir(LED_PIN_2, GPIO_OUT);
    // }

    // // Текущее время
    // uint32_t platform_time_ms(void) {
    //     // Получаем время в ms
    //     return to_ms_since_boot(get_absolute_time());
    // }
/// TASK 4.1.3 /// led-slave /// END ///


/// TASK 4.1.4 /// i2c-slave /// BEGIN ///
// Функции обратного вызова
static platform_register_read_t i2c_read_register;
static platform_register_write_t i2c_write_register;
// Номер регистра ведомого
static uint8_t i2c_register;
// Перечисляемый тип фазы передачи по протоколу i2c
static enum {   I2C_REGISTER,   // Обращение к регистру
                I2C_VALUE,      // Получение данных
                I2C_DONE        // Передача завершена
            } i2c_phase;    // Название перечисляемого типа

// Обработчик вызова по протоколу i2c // Обратный вызов
static void i2c_slave_event(i2c_inst_t *i2c, i2c_slave_event_t event) {
    // Обрабатываем значения
    switch (event) {
    case I2C_SLAVE_RECEIVE:
        //  i2c_read_byte_raw() забирает байт из очереди. Первый байт выбирает регистр, второй содержит значение.
        // Пока на входе есть данные - читаем их
        while (i2c_get_read_available(i2c)) {
            uint8_t byte = i2c_read_byte_raw(i2c);
            // Читаем регистр
            if (i2c_phase == I2C_REGISTER) {
                i2c_register = byte;
                i2c_phase = I2C_VALUE;
            // Передаем данные
            } else if (i2c_phase == I2C_VALUE) {
                i2c_write_register(i2c_register, byte);
                i2c_phase = I2C_DONE;
            }
        }//while
        break;
    case I2C_SLAVE_REQUEST:
        //  i2c_write_byte_raw() кладёт значение регистра в очередь передачи.
        // Запись данных в регистр
        i2c_write_byte_raw(i2c, i2c_read_register(i2c_register));
        break;
    case I2C_SLAVE_FINISH:
        //  Сбрасывает этап приёма. Номер регистра сохраняется для чтения после повторного START.
        // Повторный START завершает фазу записи, сохраняя номер регистра.
        i2c_phase = I2C_REGISTER;
        break;
    }

    /// ТЕОРИЯ ///
    // i2c_slave_event_t — это перечисление (enum) в SDK для Raspberry Pi Pico, 
    //  которое описывает возможные события при работе микроконтроллера 
    //  в режиме ведомого (slave) по протоколу I²C.
    // I2C_SLAVE_RECEIVE — произошла приём данных от ведущего (master).
    // I2C_SLAVE_REQUEST — ведущий отправил запрос на доступ к данным.
    // I2C_SLAVE_FINISH  — ведущее завершило передачу данных.

    // i2c_inst_t — тип-указатель на структуру экземпляра интерфейса I2C.

    // i2c_get_read_available - это инструмент, который помогает проверить, 
    //  сколько байт данных уже поступило в приёмный буфер I2C

    // i2c_read_byte_raw - неблокирующе считывает один байт 
    //  из аппаратного буфера приёма (Rx FIFO) контроллера I2C

    // i2c_write_byte_raw - инструмент для прямой записи байта 
    //  в буфер передачи (Tx FIFO) аппаратного интерфейса I2C.

    // i2c_write_register - функция обратного вызова
    // i2c_read_register  - функция обратного вызова
}
/// TASK 4.1.4 /// i2c-slave /// END ///


/// TASK 4.1.5 /// spi-slave /// BEGIN ///
// Настроить очередь spi
void platform_spi_slave_reset(void) {
    spi_init(spi1, BUS_BAUD);
    spi_set_format(spi1, 8, SPI_CPOL_1, SPI_CPHA_1, SPI_MSB_FIRST);
    spi_set_slave(spi1, true);
    // Первый принятый ведущим байт не содержит результата.
    spi_get_hw(spi1)->dr = 0x00;
}

//Возвращает питание 13 выхода (1 - false, 0 - true)
bool platform_spi_slave_selected(void) {
    return !gpio_get(SPI_SLAVE_CS);
}

// Получить информацию по протоколу spi
bool platform_spi_slave_receive(uint8_t *byte) {
    // Если ничего не пришло (не прочиталось) то выход
    if (!spi_is_readable(spi1)) return false;

    // Возврат значения
    if (byte) *byte = (uint8_t)spi_get_hw(spi1)->dr;
    else return false; // ошибка

    return true; // всё хорошо

    /// ТЕОРИЯ ///
    // spi_is_readable - Её задача — проверить, 
    //  можно ли сейчас прочитать данные с SPI-устройства
    // spi_get_hw - возвращает указатель на аппаратную структуру SPI 
    //  для указанного логического экземпляра
}

// Ответить по протоколу spi
void platform_spi_slave_reply(uint8_t byte) {
    spi_get_hw(spi1)->dr = byte;
}
/// TASK 4.1.5 /// spi-slave /// END ///



/// TASK 4.1.4 /// TASK 4.1.5 /// init-slave /// END ///
// Инициализация ведомого устройства
void platform_slave_init(uint8_t address, platform_register_read_t read_register,
                         platform_register_write_t write_register) {
    // Инициализация светодиода (выключен)
    gpio_init(LED_PIN_2);
    gpio_put(LED_PIN_2, 0);
    gpio_set_dir(LED_PIN_2, GPIO_OUT);

    // Функции обратного вызова
    i2c_read_register = read_register;
    i2c_write_register = write_register;

    // Инициализация, настраивает выводы под протокол i2c (для ведомого)
    i2c_init(i2c1, BUS_BAUD);
    gpio_disable_pulls(I2C1_SDA_PIN);
    gpio_set_function(I2C1_SDA_PIN, GPIO_FUNC_I2C);   // SDA
    gpio_disable_pulls(I2C1_SCL_PIN);
    gpio_set_function(I2C1_SCL_PIN, GPIO_FUNC_I2C);   // SCL

    // При обращении по "address" вызвать функцию (обратным вызовом)
    i2c_slave_init(i2c1, address, i2c_slave_event);

    /// ТЕОРИЯ /// п4.1.4 ///
    //  Библиотека pico_i2c_slave разрешает события контроллера, 
    //  регистрирует свой обработчик и включает I2C1_IRQ на текущем ядре. 
    //  При прерывании SDK вызывает i2c_slave_event(). 
    //  После обработки ядро возвращается к суперциклу.


    // Настроить очередь spi
    platform_spi_slave_reset();

    // Инициализация пинов CSn spi
    gpio_init(SPI_SLAVE_CS);                // Инициализация пина 13
    gpio_put(SPI_SLAVE_CS, 1);              // Подали питание на пин
    gpio_set_dir(SPI_SLAVE_CS, GPIO_OUT);   // Пин работает на выход
    gpio_pull_up(SPI_SLAVE_CS);           // Свободный вход CS подтянут к единице
    gpio_set_function(SPI_SLAVE_CS, GPIO_FUNC_SPI);  // CS // 13

    // Настройка SPI1
    // spi_init(spi1, BUS_BAUD);   //инициализирует аппаратный блок SPI1 (в функции platform_spi_slave_reset)
    // spi_set_format(spi1, 8, SPI_CPOL_1, SPI_CPHA_1, SPI_MSB_FIRST); // Настройка протокола
    gpio_set_function(SPI1_SCK_PIN, GPIO_FUNC_SPI); // SCK  // 10
    gpio_set_function(SPI1_TX_PIN, GPIO_FUNC_SPI);  // MOSI // 11
    gpio_pull_down(SPI1_RX_PIN); // Свободный вход MISO подтянут к нулю
    gpio_set_function(SPI1_RX_PIN, GPIO_FUNC_SPI);  // MISO // 12

}
/// TASK 4.1.4 /// TASK 4.1.5 /// init-slave /// END ///