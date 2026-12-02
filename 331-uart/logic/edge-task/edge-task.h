// edge-task.h — задача замера фронтов: разряжает линию RC-цепи, поднимает её
// до 2 В и опускает до 1,3 В, измеряя время каждого фронта.
// Результат отдаёт функции, переданной при запуске. Что с ним делать, задача не знает.

//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>

// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"


// Тип функции возврата значений (обратный вызов)
// результат: время фронтов в микросекундах; ok == false — порог не достигнут за 2 с
typedef void (*edge_task_callback_t)(platform_line_mode_t mode, bool ok, uint32_t rise_us, uint32_t fall_us);


// Функция запуска задачи замера фронтов (подаётся ссылка на функцию обработчик результатов и Информация о состоянии линии)
// false — замер уже идёт
bool edge_task_start(platform_line_mode_t mode, edge_task_callback_t on_done);

// вызывается на каждой итерации суперцикла, не ждёт
void edge_task_handle(void);

