// заголовочный файл задача ведомого устройства
#include "slave.h"
// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"
// // ради указателя NULL
// #include <stddef.h>
// ради доступа к данным из разных потоков
#include <stdatomic.h>

/// ТЕОРИЯ ///
/// stdatomic.h - это стандартный заголовочный файл из C11. 
//  Он нужен для работы с атомарными операциями. 
//  Его задача — дать программисту набор типов (например, atomic_int) 
//  и функций (вроде atomic_inc, atomic_swap, atomic_load) 
//  для безопасного доступа к общим данным из нескольких потоков одновременно.


// Период мигания светодиода
enum { BLINK_PERIOD_MS = 500 };

// Локальные переменные
// static uint32_t last_change; // Последний замер времени в ms
// static bool led_on; // Горит / не горит

// Состояние меняет обработчик I²C, а суперцикл читает его.
static _Atomic uint8_t led_state;

// Прочитать значение в регистре
static uint8_t read_register(uint8_t reg) {
    if (reg == SLAVE_REG_STATE) {
        // Читает значение из объекта, объявленного как std::atomic
        return atomic_load_explicit(&led_state, memory_order_relaxed);
    }

    // Код ошибки 255 (не найден номер регистра)
    return 0xFF;
}

// Записать значение в регистр
static void write_register(uint8_t reg, uint8_t value) {
    // Только запись: 'e' (0x65) включает светодиод, 'd' (0x64) - выключает
    if (reg == SLAVE_REG_CMD && (value == 'e' || value == 'd')) {
        atomic_store_explicit(&led_state, value == 'e', memory_order_relaxed);
    } else if (reg == SLAVE_REG_STATE && value <= 1) {
        atomic_store_explicit(&led_state, value, memory_order_relaxed);
    }

    /// ТЕОРИЯ /// п4.1.4 //
    //  led_state объявлена с _Atomic. 
    //  Функции atomic_store_explicit() и atomic_load_explicit() записывают и читают целое значение. 
    //  Прерывание I²C может произойти в ходе суперцикла того же ядра. 
    //  memory_order_relaxed достаточно, потому что вместе с состоянием светодиода 
    //  мы не согласуем доступ к другим данным.
}

// Запускает задачи ведомог устройства
void slave_device_init(void) {
    // Инициализация ведомого (номер регистра + две функции обратного вызова)
    platform_slave_init(SLAVE_I2C_ADDRESS, read_register, write_register);
    // // Замер времени
    // last_change = platform_time_ms();
}

// вызывается на каждой итерации суперцикла, не ждёт
void slave_device_handle(void) {
    // Включить / выключить светодиод в соответствии со значением в регистре
    platform_led_2_set(atomic_load_explicit(&led_state, memory_order_relaxed) != 0);

    // // Если период прошел
    // if (platform_time_ms() - last_change >= BLINK_PERIOD_MS) {
    //     // Последний временной интервал
    //     last_change += BLINK_PERIOD_MS;
    //     // Сменить полярность светодиода
    //     led_on = !led_on;   
    //     platform_led_2_set(led_on);
    // }
}
