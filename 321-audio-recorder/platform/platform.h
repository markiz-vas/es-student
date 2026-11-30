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
// код АЦП в вольты; код может быть дробным, например средним
float platform_adc_volts(float code);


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



/// TASK 3.2.2 /// START ///
// занят ли АЦП захватом
bool platform_adc_busy(void);

// Максимально-допустимое число отсчётов
#define PLATFORM_CAPTURE_MAX 2000
// захват count отсчётов GP26 по будильнику с периодом period_us;
// false — АЦП занят или count больше PLATFORM_CAPTURE_MAX
bool platform_capture_start(uint32_t count, uint32_t period_us);
// Проверка готовности захвата (захват запускали, и набраны все отсчёты)
bool platform_capture_done(void);  

// Структура со значениями результатов отсчётов
typedef struct {
    const uint16_t *samples;    // Ссылка на массив static uint16_t capture_samples[PLATFORM_CAPTURE_MAX];
    uint32_t count;             // Количество отсчётов (capture_count)
    uint32_t period_us;         // Период отсчёта (capture_period_us)
    uint32_t min_interval_us;   // Минимальное  время одного отсчёта (capture_times[PLATFORM_CAPTURE_MAX])
    uint32_t max_interval_us;   // Максимальное время одного отсчёта (capture_times[PLATFORM_CAPTURE_MAX])
    float handler_percent;      // доля обработчика — его общее время в процентах от времени между первым и последним отсчётом 
} platform_capture_t;

// Вернуть значения отсчётов по будильнику
// итог захвата по будильнику: отсчёты, разброс интервалов
// и доля времени ядра внутри обработчика, в процентах
void platform_capture_get(platform_capture_t *capture);
/// TASK 3.2.2 /// END ///


/// TASK 3.2.3 /// BLOCK-TASK /// START ///
// частота отсчётов АЦП в блоке и потоке
#define PLATFORM_SAMPLE_RATE_HZ 44100
// размер буфера (block_samples)
#define PLATFORM_BLOCK_MAX 8192

// блок count отсчётов GP26 через DMA, о конце сообщает прерывание DMA;
// false — АЦП занят или count больше PLATFORM_BLOCK_MAX
bool platform_block_start(uint32_t count);

// Проверка готовности блока (захват запускали, и набраны все отсчёты)
bool platform_block_done(void);
// Ссылка на блок с результатами
const uint16_t *platform_block_samples(void);

// время захвата блока, от запуска АЦП до последнего отсчёта
uint32_t platform_block_time_us(void);
/// TASK 3.2.3 /// BLOCK-TASK /// END ///



/// TASK 3.2.4 /// STREAM-TASK /// START ///
// размер буфера (stream_samples)
#define PLATFORM_STREAM_BYTES 1024

// Запустить поток
// поток: два буфера по PLATFORM_STREAM_BYTES байт по очереди; false — АЦП занят
bool platform_stream_start(uint8_t bits);   //Параметр bits пока принимает только 16. Разрядность 8 появится в дополнительном задании п3.2.7д.
// Остановить поток
void platform_stream_stop(void);

// следующий заполненный буфер по порядку или NULL, если он ещё не готов;
// samples — число отсчётов в буфере
const uint8_t *platform_stream_next(uint32_t *samples);

// буфер отправлен, его можно заполнять снова
void platform_stream_release(void);

// сколько раз DMA застал буфер неотправленным
uint32_t platform_stream_overruns(void);

// отправляет байты в порт как есть, без замены \n на \r\n
void platform_write(const void *data, uint32_t bytes);

// Вернуть длинку кадра (количество записей)
uint32_t platform_stream_samples(void);
/// TASK 3.2.4 /// STREAM-TASK /// END ///


/// TASK 3.2.5 /// TONE /// START ///
// Установить частоту в Гц; // вне 20..20000 Гц — false
bool platform_tone_set(uint32_t tone_hz);   //Параметр tone_hz -частота 

// возвращает номер пина ризистора
uint32_t platform_tone_pin(void);
/// TASK 3.2.5 /// TONE /// END ///


/// TASK 3.2.6 /// WATCHDOG-TIMER /// START ///
// сторожевой таймер; false — таймаут больше 8388 мс или равен нулю
// Включить сторожевой таймер (мс, 10-3)
bool platform_watchdog_enable(uint32_t timeout_ms);
// Обновить счетчик сторожевого таймера
void platform_watchdog_feed(void);

// был ли последний сброс по сторожевому таймеру и сколько таких сбросов подряд
bool platform_watchdog_caused_reset(uint32_t *restarts);
/// TASK 3.2.6 /// WATCHDOG-TIMER /// END ///


