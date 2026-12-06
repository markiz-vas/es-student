// заголовочный файл задача захвата блока: запускает захват блока отсчётов через DMA
#include "block-task.h"
// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"
// ради указателя NULL
#include <stddef.h>

// Локальные переменные
static uint32_t block_count;                // Длина буфера
static block_task_callback_t on_block_func; // Функция обработчика буфера

// Функция запуска задачи заполнения буфера (подаётся ссылка на функцию обработчик результатов)
bool block_task_start(uint32_t count, block_task_callback_t on_block) {
    // захват уже идёт
    if (platform_adc_busy()) return false;

    // запомнить число отсчётов и функцию
    block_count   = count;  
    on_block_func = on_block;

    // platform не начал захват — false;
    return platform_block_start(block_count);
}

// вызывается на каждой итерации суперцикла, не ждёт
// block_task_handle(): функции нет или блок не готов — выйти;
// забыть функцию, затем вызвать её с отсчётами, числом и временем
void block_task_handle(void) {
    // функции нет или блок не готов — выйти;
    if (on_block_func == NULL || !platform_block_done()) return;

    // забыть функцию, затем вызвать её с отсчётами, числом и временем
    block_task_callback_t on_block_func_tmp = on_block_func; // локальная ссылка
    on_block_func = NULL; // ссылке static присвоить значение NULL (забыть)

    // Вызов по локальной ссылке функцию обработчик данных буфера (обратный вызов)
    if (on_block_func_tmp) on_block_func_tmp(platform_block_samples(), block_count, platform_block_time_us());

    // ТЕОРИЯ // Функцию забывают до вызова, потому что она сама может запустить следующий захват.
}




