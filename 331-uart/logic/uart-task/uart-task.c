// заголовочный файл задача обмена по UART.
#include "uart-task.h"
// заголовочный файл работы со временем
#include "systime/systime.h"
// ради функции memcpy
#include <string.h>


/// Задача передаёт строку через tx и читает её через rx. В этом задании оба — UART0. ///


// пауза после передачи: 1 мс — это 115 битов на 115 200 бит/с, дольше
// 32 битов, после которых приёмник сообщает о последних байтах
#define QUIET_US 1000

// Состояние интерфейса UART
typedef enum {
    UART_STATE_IDLE,    // Бездействует
    UART_STATE_SEND,    // Передает
    UART_STATE_QUIET,   // Молчит
} uart_state_t;

static uart_state_t state;              // Состояние интерфейса
static platform_uart_t tx_uart;         // модули UART: UART0 — GP0 (TX) и GP1 (RX), UART1 — GP8 (TX) и GP9 (RX)
static platform_uart_t rx_uart;         // модули UART: UART0 — GP0 (TX) и GP1 (RX), UART1 — GP8 (TX) и GP9 (RX)
static uint8_t tx_data[UART_TASK_MAX];  // Буфер с данными
static size_t tx_size;                  // Размер данных
static size_t tx_sent;                  // Количество отправленных bit
static uint64_t quiet_start_us;         // Начало передачи
static uart_task_callback_t callback;   // Функция обратного вызова

// Функция запуска задачи обмена по uart (подаётся ссылка на функцию обработчик результатов )
// false — обмен уже идёт или байтов больше UART_TASK_MAX
bool uart_task_start(platform_uart_t tx, platform_uart_t rx, const uint8_t *data, size_t size, uart_task_callback_t on_done) {
    // Проверка корректности данных, Канал не занят. размер байт не больше заданного
    if (state != UART_STATE_IDLE || size > UART_TASK_MAX) {
        return false;
    }

    // в приёмнике не должно остаться ни байтов, ни ошибок прошлых обменов
    platform_uart_clear(rx);

    // Регистры
    tx_uart = tx;   // Передатчик
    rx_uart = rx;   // Приемник
    // скопировать определённое количество байт из одной области памяти в другую
    memcpy(tx_data, data, size);
    tx_size = size;             // Размер данных
    tx_sent = 0;                // Счетчик данных
    callback = on_done;         // Функция обратного вызова
    state = UART_STATE_SEND;    // состояние - передача
    return true;                // успешный запуск задачи uart
}

// вызывается на каждой итерации суперцикла, не ждёт
void uart_task_handle(void) {
    switch (state) {
        case UART_STATE_IDLE:  break;
        case UART_STATE_SEND:
            // дописать в очередь передачи столько, сколько в неё помещается
            while (tx_sent < tx_size && platform_uart_put(tx_uart, tx_data[tx_sent])) {
                tx_sent++;
            }

            // ушёл стоп-бит последнего символа
            if (tx_sent == tx_size && !platform_uart_busy(tx_uart)) {
                quiet_start_us = systime_us();
                state = UART_STATE_QUIET;
            }
            break;
        case UART_STATE_QUIET:
            if (systime_us() - quiet_start_us >= QUIET_US) {
                uint8_t rx_data[UART_TASK_MAX]; // буфер
                // Считать данные в буфер
                size_t size = platform_uart_read(rx_uart, rx_data, sizeof(rx_data));
                // Вернуть количество ошибок
                uint32_t errors = platform_uart_errors(rx_uart);

                // функцию вызываем последней: она сама может запустить следующий обмен
                // Состояние - uart бездействует
                state = UART_STATE_IDLE;
                // Обратный вызов функции обработчика
                callback(rx_data, size, errors);
            }
            break;
    }
}

