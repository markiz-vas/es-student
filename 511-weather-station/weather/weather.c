// weather.h // Интерфейс модуля метеостанции. Обращается к драйверам датчика bme280 и экрана ILI9341
#include "weather/weather.h"
// заголовочный файл драйвера датчика BME280 с интерфейсом pif
#include "bme280-driver/bme280-driver-pif.h"
// заголовочный файл рисует три блока цвета на экране + функции экрана метеостанции
#include "ui/ui.h"
// Интерфейс для работы с платформой
#include "interfaces/pif.h"
// Интерфейс работы с часами
#include "clock/clock.h"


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

/// W_DATCHIK /// BEGIN ///
// Инициализация драйвера BME280 по адресу address
uint8_t w_datchik_init(void *driver, uint8_t address) {
    //bme280_status_t bme280_driver_init(bme280_driver_t *driver, uint8_t address);
    return bme280_driver_init(driver, address);
}

// Проверка Датчика BME280 на работоспособность
bool w_datchik_bus_test(void *driver) {
    //bool bme280_bus_test(const bme280_driver_t *driver);
    return bme280_bus_test(driver);
}

// Проверить ID. Требует успешной init, сохраняет ready.
uint8_t w_datchik_check_id(void *sensor) {
    //bme280_status_t bme280_check_id(bme280_t *sensor) 
    return bme280_check_id(sensor);
}

// Запустить одно новое измерение и применить коэффициенты экземпляра в значениях цельсия, паскаля и влажности
uint8_t w_datchik_measure(void *sensor, void *out) {
    //bme280_status_t bme280_measure(bme280_t *sensor, bme280_sample_t *out);
    return bme280_measure(sensor, out);
}

// Запустить одно новое измерение и применить коэффициенты экземпляра в значениях уровня на выходе
uint8_t w_datchik_measure_raw(void *sensor, void *out) {
    //bme280_status_t bme280_measure_raw(bme280_t *sensor, bme280_raw_t *out);
    return bme280_measure_raw(sensor, out);
}

// Прочитать регистр в буфер заданной длины
uint8_t w_datchik_read_reg(void *sensor, uint8_t reg, uint8_t *buffer, size_t length) {
    //bme280_status_t bme280_read_reg(bme280_t *sensor, uint8_t reg, uint8_t *buffer, size_t length);
    return bme280_read_reg(sensor, reg, buffer, length);
}

// Записать в регистр буфер заданной длины
uint8_t w_datchik_write_reg(void *sensor, uint8_t reg, uint8_t value) {
    //bme280_status_t bme280_write_reg(bme280_t *sensor, uint8_t reg, uint8_t value);
    return bme280_write_reg(sensor, reg, value);
}
/// W_DATCHIK /// END ///


/// WEATHER /// BEGIN ///
// Ссылка на структуру с дисплеем метеостанции
static const ui_t *screen_ui = NULL;
// Ссылка на структуру драйвером метеостанции
static bme280_driver_t *bme280 = NULL;
// Ссылка на структуру интерфейса монотонного времени
static const time_pif_t *time = NULL;

// Следующий замер времени, когда сработает замер значений
// Переменные для замеров датчика по времени
static uint32_t period_weather_ms = 0;  // Период опроса   (мс, милисекунды, 10-3)
static uint64_t next_weather_poll_us;   // Следующий опрос (мкс, микросекунды, 10-6)

// Структура с данными (последние показания)
static weather_sample_t weather_sample = {0};


// Функция инициализации экрана (ui_t) и датчика (bme280_driver_t)
// step_ms - шаг измерений и вывода на экран значений времени (если оно задано)
bool weather_init(void *ui, void *bme_sensor, void *pif_time, uint32_t period_ms) {
    // Проверка на корректность вводимых параметров
    if (ui == NULL || bme_sensor == NULL || pif_time == NULL || period_ms == 0) return false;

    // Ссылка на структуру с дисплеем метеостанции
    screen_ui = ui;
    // Ссылка на структуру драйвером метеостанции
    bme280 = bme_sensor;
    // Ссылка на структуру интерфейса монотонного времени
    time = pif_time;

    // Тест успешной инициализации драйвера датчика
    bool is_init = bme280->sensor._init && bme280->sensor.ready;
    if (!is_init) {
        // Сначала пробуем инициализировать значением по умолчанию
        bme280_status_t status = bme280_driver_init(bme280, bme280->i2c->address);
        status = bme280_init(&bme280->sensor); // Не знаю зачем, но без этого проверка не проходит
        // В случае ошибки - выход 
        if (status != BME280_OK) return false;
    }

    // Тест Датчика
    if (!bme280_bus_test(bme280)) return false;

    // Инициализация часов
    clock_init(pif_time);

    // Установка периода
    // Сохраняем период
    period_weather_ms = period_ms;
    // Вычисляем следующее время обработки
    next_weather_poll_us = time->now_us(NULL) + (uint64_t)period_weather_ms * 1000;

    // Всё прошло хорошо
    return true;
}

// Функция для суперцикла, чтобы запустить измерения датчика на экране
void weather_handle(void) {
    // при нулевом периоде вернуться
    if (period_weather_ms == 0) return;
    if (screen_ui == NULL || bme280 == NULL || time == NULL) return;

    // Вычисление монотонного времени
    uint64_t now = time->now_us(NULL);
    // если срок next_poll_us не наступил, вернуться
    if (now < next_weather_poll_us) return;

    // Вычисляем следующее время обработки
    next_weather_poll_us = now + (uint64_t)period_weather_ms * 1000;

    // Тестовый вывод 
    // if (bme280->sensor.log) bme280->sensor.log(bme280->sensor.interface, "period_weather_ms");

    // Структура с данными
    bme280_sample_t sample;
    // Запуск измерений
    bme280_status_t status = bme280_measure(&bme280->sensor, &sample);

    // Сохранение новых результатов только при успехе
    if (status == BME280_OK) {
        // Перевод и сохранение получившихся результатов
        weather_sample = to_weather_sample(&sample);
    } 

    // Отрисовка получившихся измерений
    ui_draw_measurements(screen_ui, &weather_sample);

    // Структура с данными времени
    clock_datetime_t datetime_semple = {0};
    // Получаем текущую дату (ошибка - выход)
    if (!clock_get(&datetime_semple)) return;

    // Буферы для хранения даты и времени
    char date_txt[16] = {0};
    char time_txt[9] = {0};
    // Преобразование времени
    clock_format(&datetime_semple, date_txt, 16, time_txt, 9);

    // Отрисовка часов 
    if (!ui_draw_clock(screen_ui, date_txt, time_txt)) return;
}

// Возвращает структуру с последними измерениями
weather_sample_t get_weather_measure(void) {
    // Проверка на рабочее подключение к датчику
    if (bme280->sensor._init && bme280->sensor.ready) {
        // Возврат последних измерений
        return weather_sample; 
    }

    // Возврат нулевых значений
    weather_sample_t error_sample = {0};
    return error_sample;
}

/// WEATHER /// END ///
