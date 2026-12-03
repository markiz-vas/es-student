// uart-task.h — задача обмена по UART: передаёт байты через один модуль,
// а когда передача кончилась и линия помолчала, отдаёт принятое другим модулем
// функции, переданной при запуске. Что делать с байтами, задача не знает.

//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>
// для работы с памятью и базовыми типами данных (NULL, size_t)
#include <stddef.h>

// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"


// самый длинный обмен: блок из 64 байтов
#define UART_TASK_MAX 64

// Тип функции возврата значений (обратный вызов)
// принятые байты и признаки ошибок приёма из UARTRSR
typedef void (*uart_task_callback_t)(const uint8_t *data, size_t size, uint32_t errors);

// Функция запуска задачи обмена по uart (подаётся ссылка на функцию обработчик результатов )
// false — обмен уже идёт или байтов больше UART_TASK_MAX
bool uart_task_start(platform_uart_t tx, platform_uart_t rx, const uint8_t *data, size_t size, uart_task_callback_t on_done);

// вызывается на каждой итерации суперцикла, не ждёт
void uart_task_handle(void);



