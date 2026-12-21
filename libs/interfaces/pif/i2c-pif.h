// spi-i2c.h // Интерфейс платформы по работе с протоколом ipc
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// context - i2c_pif_t, context->context - i2c0 или i2c1
typedef bool (*i2c_pif_read_t) (void *context, uint8_t reg, uint8_t *buffer, size_t length);
typedef bool (*i2c_pif_write_t)(void *context, uint8_t reg, const uint8_t *data, size_t size);

// Буду удалять этот тип
// Хранит адрес датчика по протоколу i2c, например 0x76 для BME280
typedef struct {
    uint8_t address;
} interface_bus_t;

// Структура с функциями ввода-вывода + адрес
typedef struct {
    uint8_t address;        // Хранит адрес датчика по протоколу i2c, например 0x76 для BME280
    void *context;          // i2c0 или i2c1
    i2c_pif_read_t  read;
    i2c_pif_write_t write;
} i2c_pif_t;

