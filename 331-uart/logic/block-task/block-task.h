// block-task.h — задача захвата блока: запускает захват блока отсчётов через DMA
// и, когда блок готов, отдаёт его функции, переданной при запуске.
// Что делать с отсчётами, задача не знает.

//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>

// Тип функции возврата значений заполненного буфера (п3.2.3)
// готовый блок: отсчёты, их число и время захвата
typedef void (*block_task_callback_t)(const uint16_t *samples, uint32_t count, uint32_t time_us);

// Функция запуска задачи заполнения буфера (подаётся ссылка на функцию обработчик результатов)
// false — АЦП занят или блок больше, чем помещается в буфер
bool block_task_start(uint32_t count, block_task_callback_t on_block);

// вызывается на каждой итерации суперцикла, не ждёт
void block_task_handle(void);