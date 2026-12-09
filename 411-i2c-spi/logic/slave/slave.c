// заголовочный файл задача ведомого устройства
#include "slave.h"
// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform/platform.h"
// // ради указателя NULL
// #include <stddef.h>


// Период мигания светодиода
enum { BLINK_PERIOD_MS = 500 };

// Локальные переменные
static uint32_t last_change; // Последний замер времени в ms
static bool led_on; // Горит / не горит

// Запускает задачи ведомог устройства
void slave_device_init(void) {
    // Инициализация ведомого
    platform_slave_init();
    // Замер времени
    last_change = platform_time_ms();
}

// вызывается на каждой итерации суперцикла, не ждёт
void slave_device_handle(void) {
    // Если период прошел
    if (platform_time_ms() - last_change >= BLINK_PERIOD_MS) {
        // Последний временной интервал
        last_change += BLINK_PERIOD_MS;
        // Сменить полярность светодиода
        led_on = !led_on;   
        platform_led_2_set(led_on);
    }
}
