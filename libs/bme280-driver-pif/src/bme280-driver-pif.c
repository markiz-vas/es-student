// заголовочный файл драйвера датчика BME280 с интерфейсом pif
#include "bme280-driver/bme280-driver-pif.h"

// Прочитать регистр или блок.
static bool bme280_read(void *interface, uint8_t reg, uint8_t *buffer, size_t length) {
    // Проверка на корректность ссылок
    if (interface == NULL || buffer == NULL) return false;

    // Структура с интерфейсом шины (i2c_pif_t.address)
    const i2c_pif_t *i2c = interface;
    // Вызываем функцию интерфейса (определена в platform)
    return i2c->read(interface, reg, buffer, length);
}

// Записать данные (data) размером (size) в регистр (reg)
static bool bme280_write(void *interface, uint8_t reg, const uint8_t *data, size_t size) {
    // Проверка на корректность ссылок
    if (interface == NULL || data == NULL) return false;

    // Структура с интерфейсом шины (i2c_pif_t.address)
    const i2c_pif_t *i2c = interface;
    // Вызываем функцию интерфейса (определена в platform)
    return i2c->write(interface, reg, data, size);
}

// // Монотонные часы платформы в микросекундах
// static uint64_t bme280_time_us(void *interface) {
//     (void)interface;        // не использует interface
//     return time_us_64();    // Возвращает монотонное время в микросекундах

//     /// ТЕОРИЯ /// п4.2.2 ///
//     //  Часы дают драйверу время в микросекундах, по ним он ограничивает ожидание.
// }


// Инициализация драйвера bme280
void bme280_init_pif(bme280_driver_t *driver,       // Драйвер bme280
                    i2c_pif_t *pif_i2c,             // Протокол i2c
                    bme280_time_us_fn time_us_fn,   // Функция времени (обязательно определяется вне драйвера)
                    bme280_log_fn log_fn)           // Функция вывода лога (может быть NULL)
{
    // Настроенный протокол работы с функциями ввода-вывода по протоколу i2c
    driver->i2c = pif_i2c;

    // Настройка драйвера BME280
    driver->sensor.interface = pif_i2c;     // адрес датчика по протоколу i2c
    driver->sensor.read    = bme280_read;   // функция чтения (обратный вызов)
    driver->sensor.write   = bme280_write;  // функция записи (обратный вызов)
    driver->sensor.time_us = time_us_fn;    // функция времени (обратный вызов)
    driver->sensor.log     = log_fn;        // функция лога (обратный вызов)

    // Настраивается отдельно
    // driver->sensor.log     = NULL;              // функция лога (обратный вызов)
}

// Передать функцию обратного вызова для вывода лога
void bme280_set_log(bme280_driver_t *driver, bme280_log_fn log_fn) {
    driver->sensor.log = log_fn;
}

// Инициализация драйвера BME280 по адресу address
bme280_status_t bme280_driver_init(bme280_driver_t *driver, uint8_t address) {
    // Сохраняем адрес
    driver->i2c->address = address;

    // Инициализация драйвера i2c для BME280
    return bme280_init(&driver->sensor);
}

// Проверка Датчика BME280 на работоспособность
bool bme280_bus_test(const bme280_driver_t *driver) {
    // Проверка id
    if(bme280_check_id(&driver->sensor) != BME280_OK) return false;

    // Проверка _init и ready
    return driver->sensor._init && driver->sensor.ready;
}

