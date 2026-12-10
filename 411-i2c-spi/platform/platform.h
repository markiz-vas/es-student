// platform.h // Модуль работы с железом (gpio_, stdio_)
//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>
// для работы с памятью и базовыми типами данных (NULL, size_t)
#include <stddef.h>


// запускает стандартный ввод-вывод и настраивает выводы
void platform_master_init(void);

// включить светодиод
void platform_led_set(bool on);
// включен ли светодиод
bool platform_led_get(void);
// возвращает номер пина
uint32_t platform_led_pin(void);


/// TASK 4.1.1 /// i2c /// BEGIN ///
// Запись регистра по I²C // Отправить один байт по протоколу i2c
bool platform_i2c_write(uint8_t address, uint8_t reg, uint8_t value);
// Чтение регистра по I²C // Прочитать один байт по протоколу i2c
bool platform_i2c_read(uint8_t address, uint8_t reg, uint8_t *value);
/// TASK 4.1.1 /// i2c /// END ///

/// TASK 4.1.2 /// spi /// BEGIN ///
// Количество пинов CSn для протокола spi
#define PLATFORM_SPI_CS_COUNT 2
// Запись по протоколу spi
void platform_spi_write(uint8_t cs, uint8_t command, uint8_t value);
// Чтение по протоколу spi
uint8_t platform_spi_read(uint8_t cs, uint8_t command, uint8_t pause_us);
/// TASK 4.1.2 /// spi /// END ///


/// TASK 4.1.3 /// led-slave /// BEGIN ///
// Запускаем второе ядро и мультизадачность
void platform_start_core1(void (*entry)(void));
// включить светодиод второй
void platform_led_2_set(bool on);
    // // Инициализация ведомого устройства
    // void platform_slave_init(void);
    // // Текущее время
    // uint32_t platform_time_ms(void);
/// TASK 4.1.3 /// led-slave /// END ///


/// TASK 4.1.4 /// i2c-slave /// BEGIN ///
// Функции обратного вызова для записи и чтения регистра по протоколу i2c
typedef uint8_t (*platform_register_read_t)(uint8_t reg);
typedef void (*platform_register_write_t)(uint8_t reg, uint8_t value);
// Инициализация ведомого устройства
void platform_slave_init(uint8_t address, platform_register_read_t read_register,
                         platform_register_write_t write_register);
/// TASK 4.1.4 /// i2c-slave /// END ///


/// TASK 4.1.5 /// spi-slave /// BEGIN ///
// Настроить очередь spi
void platform_spi_slave_reset(void);
//Возвращает питание 13 выхода (1 - false, 0 - true)
bool platform_spi_slave_selected(void);
// Получить информацию по протоколу spi
bool platform_spi_slave_receive(uint8_t *byte);
// Ответить по протоколу spi
void platform_spi_slave_reply(uint8_t byte);
/// TASK 4.1.5 /// spi-slave /// END ///