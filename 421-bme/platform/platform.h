// platform.h // Модуль работы с железом (gpio_, stdio_)
//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>
// для работы с памятью и базовыми типами данных (NULL, size_t)
#include <stddef.h>

// включить светодиод
void platform_led_set(bool on);
// включен ли светодиод
bool platform_led_get(void);
// возвращает номер пина
uint32_t platform_led_pin(void);
// включить светодиод второй
void platform_led_2_set(bool on);


/// TASK 4.2.1 /// bme-read /// BEGIN ///
// Хранит адрес датчика (0x76)
typedef struct {
    uint8_t address;
} platform_bme_bus_t;

// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void);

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


/// TASK 4.2.4 /// bme-tm /// BEGIN ///

/// TASK 4.2.4 /// bme-tm /// END ///
