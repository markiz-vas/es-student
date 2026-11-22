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
// возвращает номер пина led
uint32_t platform_led_pin(void);

// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(platform_button_t btn);
// возвращает номер пина button
uint32_t platform_button_pin(platform_button_t btn);


// напряжение на входе АЦП, выводе GP26, в вольтах
float platform_voltage_read(void);
// возвращает номер пина adc
uint32_t platform_adc_pin(void);
// возвращает номер канала adc
uint32_t platform_adc_channel(void);

// температура кристалла по встроенному датчику, градусы Цельсия
float platform_temp_read(void);
// возвращает номер канала температуры
uint32_t platform_adc_temp_channel(void);

// включить/выключить питание резистра (3,3 В на GP22 или ноль)
void platform_charge_set(bool on);
// возвращает номер пина ризистора
uint32_t platform_charge_pin(void);


// индикатор: светодиод мигает по будильнику, независимо от суперцикла;
// false — период меньше 10 мс или больше 60 000 мс
bool platform_blink_start(uint32_t period_ms);
// гасит светодиод и возвращает число переключений с запуска
uint32_t platform_blink_stop(void);

