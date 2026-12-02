// заголовочный файл задача замера фронтов: разряжает линию RC-цепи, поднимает её
// до 2 В и опускает до 1,3 В, измеряя время каждого фронта.
#include "edge-task.h"
// ради указателя NULL
#include <stddef.h>
// заголовочный файл работы со временем
#include "systime/systime.h"

// #include <string.h>


// пороги (TIMEOUT - 2 секунды)
#define EMPTY_V 0.05f
#define RISE_V 2.0f
#define FULL_V 3.2f
#define FALL_V 1.3f
#define TIMEOUT_US 2000000

// Задача — машина из пяти состояний. Каждая фаза ждёт своего порога не дольше 2 с.
// Состояние напряжения
typedef enum {
    IDLE,       // 0 - ничего не меняется
    DISCHARGE,  // 1 - ноль, узел разряжается
    RISE,       // 2 - единица, идёт фронт вверх
    CHARGE,     // 3 - единица, узел дозаряжается
    FALL,       // 4 - ноль, идёт фронт вниз
} edge_state_t;

// Локальные переменные
static edge_state_t edge_state;           // состояние
static platform_line_mode_t line_mode;    // режим линии
static edge_task_callback_t on_done_func; // функция результата
static uint64_t phase_start;              // начало фазы
static uint32_t front_rise_us;            // время фронта вверх

// Устанавливаем необходимый уровень
static void enter(bool high, edge_state_t new_state) {
    // уровень на линии через platform_line_set(), начало фазы — сейчас, новое состояние
    platform_line_set(line_mode, high); // установка типа линии и уровня
    phase_start = systime_us();         // начало фазы — сейчас
    edge_state = new_state;             // новое состояние
}

// Уровень установлен
static void finish(bool ok, uint32_t front_fall_us) {
    // состояние IDLE
    edge_state = IDLE;  
    // затем вызов функции результата
    if (on_done_func) on_done_func(line_mode, ok, front_rise_us, front_fall_us);
}

// Функция запуска задачи замера фронтов (подаётся ссылка на функцию обработчик результатов и Информация о состоянии линии)
// false — замер уже идёт
bool edge_task_start(platform_line_mode_t mode, edge_task_callback_t on_done) {
    // замер уже идёт — false
    if (edge_state != IDLE) return false;

    // запомнить режим и функцию
    line_mode = mode;
    on_done_func = on_done;
    // front_rise_us = 0;
    // phase_start = 0;

    // ноль на линии, состояние DISCHARGE
    enter(false, DISCHARGE);
    // IDLE - edge_task_start() ставит ноль и переходит в DISCHARGE

    return true;
}

// вызывается на каждой итерации суперцикла, не ждёт
void edge_task_handle(void) {
    // в IDLE ничего; иначе прошедшее время фазы и напряжение узла, переходы по таблице, фаза дольше TIMEOUT_US — finish(false, 0)
    if (edge_state == IDLE) return;

    // читаем часы
    uint64_t now_us = systime_us();

    // Если прошло 2 сек - вызов функции с результатом
    if (now_us - phase_start > TIMEOUT_US) {
        finish(false, 0); // ok = false, front_fall_us = 0
        return;
    }

    // Читаем напряжение с GP26
    float voltage = platform_voltage_read();

    // переходы по таблице
    switch (edge_state) {
        case DISCHARGE:
            // узел ниже 0,05 В — единица на линии, начало отсчёта, RISE
            if (voltage < EMPTY_V) {
                enter(true, RISE);
            }
            break;
        case RISE:
            // узел выше 2 В — время фронта вверх запомнено, CHARGE
            if (voltage > RISE_V) {
                front_rise_us = now_us - phase_start;
                edge_state = CHARGE;
            }
            break;
        case CHARGE:
            // узел выше 3,2 В — ноль на линии, начало отсчёта, FALL
            if (voltage > FULL_V) {
                enter(false, FALL);
            }
            break;
        case FALL:
            // узел ниже 1,3 В — результат отдаётся функции,
            if (voltage < FALL_V) {
                finish(true, now_us - phase_start);
            }
            break;
        // Ничего не делаем (до сюда прога не дойдет)
        case IDLE:
        default:
            break;
    }// switch
}