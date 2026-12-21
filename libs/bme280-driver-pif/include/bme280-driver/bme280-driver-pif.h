// bme280-driver-pif.h - заголовочный файл драйвера датчика BME280
#ifndef BME280_DRIVER_PIF_H
#define BME280_DRIVER_PIF_H

#include <stdbool.h>    // ради типа bool
#include <stddef.h>     // для работы с памятью и базовыми типами данных (NULL, size_t)
#include <stdint.h>     // ради типа uintptr_t, uint32_t, uint16_t, uint8_t

// заголовочный файл драйвера датчика BME280
#include "bme280-driver/bme280-driver.h"
// Интерфейс платформы по работе с протоколом ipc
#include "pif/i2c-pif.h"    


// // Хранит адрес датчика (0x76)
// typedef struct {
//     uint8_t address;
// } interface_bus_t;

// Структура Драйвера датчика с шиной (interface) и протоколом i2c
typedef struct {
    bme280_t sensor;        // Экземпляр датчика BME280
    i2c_pif_t *i2c;         // Протокол i2c0    // Датчик BME280
} bme280_driver_t;


// Инициализация драйвера bme280
void bme280_init_pif(bme280_driver_t *driver,       // Драйвер bme280
                    i2c_pif_t *pif_i2c,             // Протокол i2c
                    bme280_time_us_fn time_us_fn,   // Функция времени (обязательно определяется вне драйвера)
                    bme280_log_fn log_fn);          // Функция вывода лога (может быть NULL)

// Передать функцию обратного вызова для вывода лога
void bme280_set_log(bme280_driver_t *driver, bme280_log_fn log_fn);

// Инициализация драйвера BME280 по адресу address
bme280_status_t bme280_driver_init(bme280_driver_t *driver, uint8_t address);

// Проверка Датчика BME280 на работоспособность
bool bme280_bus_test(const bme280_driver_t *driver);

#endif /* BME280_DRIVER_PIF_H */
