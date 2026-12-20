// platform.h // Модуль работы с железом (gpio_, stdio_)
//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// // ради типа uintptr_t, uint32_t, uint16_t, uint8_t
// #include <stdint.h>
// // для работы с памятью и базовыми типами данных (NULL, size_t)
// #include <stddef.h>

// подключение ссылок на библиотеку platform interface (libs)
// содержит структуру данных pif_t
#include "interfaces/pif.h"

// запускает стандартный ввод-вывод и настраивает выводы
// pif_t - структура с данными об интерфейсах из библиотек pif
pif_t *platform_init(void);

// включить светодиод
void platform_led_set(bool on);
