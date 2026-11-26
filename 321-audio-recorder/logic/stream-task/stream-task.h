// stream-task.h — задача потока: забирает у platform заполненные буферы
// отсчётов по порядку и отдаёт каждый кадром функции, переданной при запуске.
// Как кадр попадёт на компьютер, задача не знает.

//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>

// Состояние потока
typedef enum {
    STREAM_STATE_IDLE,  // 0 - выключен
    STREAM_STATE_RUN,   // 1 - запущен
} stream_state_t;

// синхрослово: в памяти и в канале байты a5 5a
#define STREAM_SYNC_WORD 0x5aa5

// заголовок кадра по приложению А ТЗ: синхрослово, номер, число отсчётов;
// три поля по 16 бит, младший байт первым, без промежутков
typedef struct {
    uint16_t sync_word;
    uint16_t number;
    uint16_t count;
} stream_header_t;

// тип-определение функции (для обратного вызова)
// функция, которой задача отдаёт заголовок и данные каждого кадра
typedef void (*stream_task_callback_t)(const stream_header_t *header, const uint8_t *data, uint32_t bytes);

// Инициализация, привязка функций обратного вызова
void stream_task_init(stream_task_callback_t on_frame);

// вызывается на каждой итерации суперцикла, не ждёт
void stream_task_handle(void);

// Функция запуска задачи потока (состоянии STREAM_STATE_RUN)
// bits — 16 или 8; false — АЦП занят или разрядность не та
bool stream_task_start(uint8_t bits);

// Останавливаем задачу потока (состоянии STREAM_STATE_IDLE)
void stream_task_stop(void);

// Возвращает состояние потока
stream_state_t stream_task_get_state(void);
// Возвращает длину данных (8 или 16 бит)
uint8_t stream_task_get_bits(void);

// итог потока с последнего запуска (кадры)
uint32_t stream_task_get_frames(void);
// итог потока с последнего запуска (данные)
uint32_t stream_task_get_samples(void);
// итог потока с последнего запуска (пропуски)
uint32_t stream_task_get_overruns(void);


