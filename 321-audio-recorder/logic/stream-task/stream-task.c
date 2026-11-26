// заголовочный файл задача потока: забирает у platform заполненные буферы
#include "stream-task.h"
// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"
// ради указателя NULL
#include <stddef.h>



// Локальные переменные
// Состояние потока
static stream_state_t stream_state;   
// Функция обработчика потока (задается в stream_task_init)
static stream_task_callback_t on_stream_func; 
// заголовок кадра по приложению А ТЗ: синхрослово, номер, число отсчётов;
static stream_header_t stream_header;
// длина разрядности одного значения в потоке
static uint8_t stream_bits;
// Общее количество переданных данных (в отсчетах, не в байтах)
static uint32_t stream_count_samples;

// Инициализация, привязка функций обратного вызова
void stream_task_init(stream_task_callback_t on_frame) {
    // stream_task_init(): запомнить функцию для кадров, состояние IDLE
    // Функция обратного вызова
    on_stream_func = on_frame;
    // Состояние потока (выключен)
    stream_state = STREAM_STATE_IDLE;

    // Длина разрядности одного значения в потоке
    stream_bits = 16; // по умолчанию 2 байта (задаётся в stream_task_start)

    // Заголовок кадра (начальные значения)
    stream_header.sync_word = STREAM_SYNC_WORD;
    stream_header.number    = 0; // номер кадра
    stream_header.count     = 0; // число отсчетов (данных) 

    // Общее количество переданных данных (в отсчетах, не в байтах)
    stream_count_samples    = 0;
}

// вызывается на каждой итерации суперцикла, не ждёт
void stream_task_handle(void) {
    // stream_task_handle(): в состоянии RUN, если platform отдал буфер:
    //     заголовок — синхрослово STREAM_SYNC_WORD, номер, число отсчётов
    //     байтов — отсчётов × 2 при 16 битах, отсчётов при 8
    //     отдать заголовок и буфер функции, буфер вернуть platform
    //     номер, число кадров и отсчётов — вперёд
    
    // Поток не запущен
    if (stream_state == STREAM_STATE_IDLE) return;  // Ранний выход
    
    // в состоянии RUN, если platform отдал буфер:
    if (stream_state == STREAM_STATE_RUN) {
        // Текущее количество полученных данных из буфера
        uint32_t samples; 
        // Ссылка на буфер (NULL - нет заполненного буфера)
        const uint8_t *buffer = platform_stream_next(&samples);

        // Есть заполнненный буфер
        if (buffer != NULL) {
            // заголовок — синхрослово STREAM_SYNC_WORD, номер, число отсчётов
            stream_header.sync_word = STREAM_SYNC_WORD; // обе операции можно не делать (эта в init)
            stream_header.count = (uint16_t)samples;    // обе операции можно не делать (эта в start)

            // байтов — отсчётов × 2 при 16 битах, отсчётов при 8
            //uint32_t bytes = (stream_bits == 16) ? samples * 2 : samples;
            uint32_t bytes = samples * (stream_bits / 8); // Возможно дольше, но универсальнее

            // Есть функция обратного вызова
            if (on_stream_func != NULL) {
                // отдать заголовок и буфер функции, буфер вернуть platform
                on_stream_func(&stream_header, buffer, bytes);
                // Мы отправили данный буфер, можно переходить к следующему
                platform_stream_release();

                // номер, число кадров и отсчётов — вперёд
                stream_header.number++;          // номер следующего кадра
                stream_count_samples += samples; // Количество переданных данных
            }
        }
    }// RUN
}

// Функция запуска задачи потока (состоянии STREAM_STATE_RUN)
// bits — 16 или 8; false — АЦП занят или разрядность не та
bool stream_task_start(uint8_t bits) {
    // stream_task_start(): поток уже идёт или platform его не начал — false;
    // Проверка на запущенный поток
    if (stream_state == STREAM_STATE_RUN) return false;

    // Проверка на разрядность (успех - сохраняем разрядность)
    if (bits == 8 || bits == 16) stream_bits = bits;
    else return false; // не та разрядность
    
    // Запускаем поток
    if (platform_stream_start(stream_bits)) {
        // номер кадра и итог — с нуля, состояние RUN
        stream_header.number = 0; // номер кадра
        stream_header.count  = platform_stream_samples(); // число отсчетов (данных), длина кадра
        stream_count_samples = 0; // Общее количество переданных данных
        stream_state = STREAM_STATE_RUN; // Состояние - поток запущен
    } else {
        return false; // Поток не запустился
    }
    
    return true; // Поток запущен
}

// Останавливаем задачу потока (состоянии STREAM_STATE_IDLE)
void stream_task_stop(void) {
    // остановить поток в platform
    platform_stream_stop();
    // состояние IDLE
    stream_state = STREAM_STATE_IDLE; // Состояние - поток остановлен
}

// Возвращает состояние потока
stream_state_t stream_task_get_state(void) {
    return stream_state;
}

// Возвращает длину данных (8 или 16 бит)
uint8_t stream_task_get_bits(void) {
    return stream_bits;
}


// итог потока с последнего запуска (кадры)
uint32_t stream_task_get_frames(void) {
    // Количество отправленных кадров (если был отправлен хоть один кадр, то number > 0)
    return stream_header.number; 
}

// итог потока с последнего запуска (данные)
uint32_t stream_task_get_samples(void) {
    return stream_count_samples;
}

// итог потока с последнего запуска (пропуски)
uint32_t stream_task_get_overruns(void) {
    return platform_stream_overruns();
}






