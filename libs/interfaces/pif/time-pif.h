// time-pif.h // Интерфейс платформы по работе со встроенным монотонным временем
#pragma once

#include <stdint.h>

typedef void     (*time_pif_delay_ms_t)(void *context, uint32_t ms);
typedef uint64_t (*time_pif_now_ms_t)  (void *context);
typedef uint64_t (*time_pif_now_us_t)  (void *context);

typedef struct {
    void *context;                // void
    time_pif_delay_ms_t delay_ms; // Блокирующее ожидание времени в мс (10-3) 
    time_pif_now_ms_t   now_ms  ; // Количество времени с ms, которые прошли с запуска системы
    time_pif_now_us_t   now_us  ; // Количество времени с us, которые прошли с запуска системы
} time_pif_t;
