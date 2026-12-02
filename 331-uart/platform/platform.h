// platform.h // Модуль работы с железом (gpio_, stdio_)
//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// ради типа uintptr_t, uint32_t, uint16_t, uint8_t
#include <stdint.h>

// Кнопки на плате и пины к которым они подключены (номера задаются в platform.c в init)
typedef enum {
    BUTTON_SWITCH,  // 0 кнопка переключения режима работы светодиода
    BUTTON_PERIOD,  // 1 кнопка переключения частоты мигания светодиода
    BUTTONS_COUNT,  // 2 - количество кнопок (автоинкремент при создании типа по умолчанию)
} platform_button_t;



// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void);

// включить светодиод
void platform_led_set(bool on);
// включен ли светодиод
bool platform_led_get(void);
// возвращает номер пина
uint32_t platform_led_pin(void);

// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(platform_button_t btn);
// возвращает номер пина
uint32_t platform_button_pin(platform_button_t btn);


/// TASK 3.1.1 /// voltage_read /// BEGIN ///
// напряжение на входе АЦП, выводе GP26, в вольтах
float platform_voltage_read(void);
// возвращает номер пина adc
uint32_t platform_adc_pin(void);
// возвращает номер канала adc
uint32_t platform_adc_channel(void);
// код АЦП в вольты; код может быть дробным, например средним
float platform_adc_volts(float code);


// температура кристалла по встроенному датчику, градусы Цельсия
float platform_temp_read(void);
// возвращает номер канала температуры
uint32_t platform_adc_temp_channel(void);
/// TASK 3.1.1 /// voltage_read /// END ///

/// TASK 3.3.1 /// line-mode edge_task /// BEGIN ///
// Информация о состоянии линии
// режим вывода GP22, который ведёт линию RC-цепи
typedef enum {
    PLATFORM_LINE_PUSH_PULL,    // Двухтактный драйвер (англ. push-pull)
    PLATFORM_LINE_OPEN_DRAIN,   // Открытый сток (англ. open drain)
} platform_line_mode_t;

// единица или ноль на линии; в режиме открытого стока единица —
// отпущенная линия, которую поднимает внутренняя подтяжка
void platform_line_set(platform_line_mode_t mode, bool high);
// возвращает номер пина линии RC-цепи
uint32_t platform_line_pin(void);
/// TASK 3.3.1 /// line-mode edge_task /// END ///
