#include "weather/weather.h"

#include "bme280-driver/bme280-driver-pif.h"

// Переводит значения из исходных в градусы цельсия, мм ртутного столба и влажность в %
// int32_t temperature_centi_c;  /**< Сотые доли градуса Цельсия. */
// uint32_t pressure_pa;         /**< Паскали. */
// uint32_t humidity_milli_pct;  /**< Тысячные доли процента влажности. */
static weather_sample_t to_weather_sample(const bme280_sample_t *raw) {
    // Промежуточные значения
    bool negative = raw->temperature_centi_c < 0;
    uint32_t centi = (uint32_t)raw->temperature_centi_c;
    uint32_t deci = ((negative ? 0u - centi : centi) + 5u) / 10u;

    // создаёт структуру для возврата
    return (weather_sample_t) {
        .temperature_deci_c = negative ? -(int32_t)deci : (int32_t)deci,
        .pressure_mm_hg = (raw->pressure_pa * 1000u + 66661u) / 133322u,
        .humidity_deci_pct = raw->humidity_milli_pct / 100u + (raw->humidity_milli_pct % 100u >= 50u),
    };
}


// По моему мнению не хватает открытой функции, которая бы вызвала to_weather_sample

/// ТЕОРИЯ /// п5.1.1 ///
//  Вызывает bme280_init() и bme280_measure(). 
//  Обновляет три показания вместе по результату одного опроса. 
//  Пересчитывает показания в единицы прибора с точностью из Ф2. 
//  Передаёт их в своём типе weather_sample_t и признак доступности экрану и обработчику measure. 
//  Экран и обработчик выводят готовые числа без пересчёта. 
//  Экран и обработчик не подключают заголовок драйвера. 
//  Обработчик читает готовые данные без отдельного опроса датчика.