// platform.h // Модуль работы с железом (gpio_, stdio_)
//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>
// для работы с памятью и базовыми типами данных (NULL, size_t)
#include <stddef.h>

// подключение ссылок на библиотеку platform interface (libs)
// содержит структуру данных pif_t
#include "interfaces/pif.h"

// запускает стандартный ввод-вывод и настраивает выводы
// pif_t - структура с данными об интерфейсах из библиотек pif
pif_t *platform_init(void);

// включить светодиод
void platform_led_set(bool on);


/// TASK 4.2.1 /// bme-read /// BEGIN ///
// Хранит адрес датчика (0x76)
typedef struct {
    uint8_t address;
} platform_bme_bus_t;

// Прочитать регистр или блок.
bool platform_bme_read(void *interface, uint8_t reg, uint8_t *buffer, size_t length);
// Вывести сообщение за ограниченное время.
void platform_bme_log(void *interface, const char *message);
/// TASK 4.2.1 /// bme-read /// END ///


/// TASK 4.2.2 /// bme-write /// BEGIN ///
// Записать данные (data) размером (size) в регистр (reg)
bool platform_bme_write(void *interface, uint8_t reg, const uint8_t *data, size_t size);
// Монотонные часы платформы в микросекундах
uint64_t platform_time_us(void *interface);
/// TASK 4.2.2 /// bme-write /// END ///

