// заголовочный файл драйвера датчика BME280
// #include "bme280-driver/bme280-driver.h" // правильный путь к библиотеке
#include "bme280-driver.h"                  // неправильный путь к библиотеке, но так в задании

// Заголовочный файл с константами регистра драйвера BME280
#include "bme280-regs.h"


// Константы времени ожидания
enum { 
    RESET_STARTUP_US = 2000, //  2 мс
    READY_TIMEOUT_US = 20000 // 20 мс
};

// После сброса и после запуска измерения драйвер ждёт, пока датчик закончит работу.
// Ожидание ограничено по часам платформы.
static bme280_status_t wait_ready(bme280_t *sensor, bool resetting) {
    // Ожидание после старта
    uint64_t start = sensor->time_us(sensor->interface);
    if (resetting) {
        // Пустой цикл (блокирующий)
        while (sensor->time_us(sensor->interface) - start < RESET_STARTUP_US) {
        }
    }

    // Ожидание таймаута
    while (sensor->time_us(sensor->interface) - start < READY_TIMEOUT_US) {
        uint8_t regs[2] = {0};
        if (!sensor->read(sensor->interface, REG_STATUS, regs, resetting ? 1 : 2))
            return BME280_IO_ERROR;

        if (sensor->time_us(sensor->interface) - start >= READY_TIMEOUT_US)
            break;

        if (resetting ? !(regs[0] & STATUS_IM_UPDATE)
                      : !(regs[0] & STATUS_MEASURING) && !(regs[1] & MODE_MASK))
            return BME280_OK;
    }

    if (sensor->log != NULL)
        sensor->log(sensor->interface, resetting
            ? "Истекло время ожидания после сброса"
            : "Истекло время ожидания измерения");

    return BME280_TIMEOUT;

    /// ТЕОРИЯ /// п4.2.2 ///
    //  После сброса драйвер сначала выжидает 2 мс. Это время запуска из таблицы характеристик. 
    //  Затем он ждёт, пока сбросится im_update, то есть пока датчик скопирует коэффициенты. 
    //  После запуска измерения драйвер читает сразу status и ctrl_meas и ждёт, 
    //  пока сбросятся и measuring, и биты режима. 
    //  Так он дождётся возврата в сон, даже если status прочитан раньше, чем измерение началось. 
    //  При ×1 для трёх каналов измерение длится не дольше 9,3 мс по § 9.1, а предел ожидания 20 мс. 
    //  Время проверяется ещё раз после чтения, поэтому ответ, полученный позже срока, не принимается.
}

// Запись одного байта в регистр
static bool write_byte(bme280_t *sensor, uint8_t reg, uint8_t value) {
    return sensor->write(sensor->interface, reg, &value, 1);

    //  В драйвере одна внутренняя функция передаёт один байт. 
    //  Её вызывают и публичная запись, и инициализация.
}

// Проверка ID подключенного устройства
static bme280_status_t check_id(bme280_t *sensor) {
    // Идентификатор устройства (нам нужен 0x60)
    uint8_t id;
    // Функция платформы сообщила о сбое обмена с устройством.
    if (!sensor->read(sensor->interface, REG_ID, &id, 1)) return BME280_IO_ERROR;

    // Прочитан идентификатор устройства, отличный от 0x60.
    return id == CHIP_ID ? BME280_OK : BME280_WRONG_DEVICE;
}

// преобразует два байта из массива uint8_t в 16-битное целое число типа uint16_t
static uint16_t le16(const uint8_t *bytes) {
    return (uint16_t)bytes[0] | (uint16_t)bytes[1] << 8;
    /// ТЕОРИЯ п4.2.3 ///
    // le16() собирает 16-битное поле, у которого младший байт идёт первым.
}

// какие-то странные преобразования со знаком (sign != 0, иначе непредсказуемая ошибка)
static int16_t signed_field(uint16_t value, uint16_t sign) {
    return (int16_t)((int32_t)(value ^ sign) - sign);
    /// ТЕОРИЯ п4.2.3 ///
    // signed_field() расширяет знак. Аргумент sign равен старшему биту поля, 
    //  0x8000 для 16 битов, 0x800 для 12 и 0x80 для 8.
}

// Получить калибровочные значения датчика
static bool read_calibration(bme280_t *sensor, bme280_calibration_t *out) {
    // Проверка на корректность настройки датчика
    if (sensor       == NULL) return false;
    if (out          == NULL) return false;
    if (sensor->read == NULL) return false;
    if (sensor->interface == NULL) return false;

    // Два буфера
    uint8_t tp[26], h[7];

    // прочитать 26 байтов с REG_CAL_TP_H1 в tp и 7 байтов с REG_CAL_H2_H6 в h
    // передать sensor->interface первым аргументом обоих вызовов read
    // при сбое любого чтения вернуть false
    // Функция Чтения в буфер (обратный вызов)
    if (!sensor->read(sensor->interface, REG_CAL_TP_H1, tp, 26)) return false;
    if (!sensor->read(sensor->interface, REG_CAL_H2_H6,  h,  7)) return false;

    // Заполнить структуру калибровочных коэффициентов
    // Заводские коэффициенты экземпляра. Имена соответствуют BME280 Datasheet.
    *out = (bme280_calibration_t) {
        // данные по таблице 16                         // Register Address | Register content | Data type
        .dig_T1 = le16(tp + 0),                         // 0x88 / 0x89 dig_T1 [7:0] / [15:8] unsigned short
        .dig_T2 = signed_field(le16(tp +  2), 0x8000),  // 0x8A / 0x8B dig_T2 [7:0] / [15:8] signed short
        .dig_T3 = signed_field(le16(tp +  4), 0x8000),  // 0x8C / 0x8D dig_T3 [7:0] / [15:8] signed short
        .dig_P1 = le16(tp +  6),                        // 0x8E / 0x8F dig_P1 [7:0] / [15:8] unsigned short
        .dig_P2 = signed_field(le16(tp +  8), 0x8000),  // 0x90 / 0x91 dig_P2 [7:0] / [15:8] signed short
        .dig_P3 = signed_field(le16(tp + 10), 0x8000),  // 0x92 / 0x93 dig_P3 [7:0] / [15:8] signed short
        .dig_P4 = signed_field(le16(tp + 12), 0x8000),  // 0x94 / 0x95 dig_P4 [7:0] / [15:8] signed short
        .dig_P5 = signed_field(le16(tp + 14), 0x8000),  // 0x96 / 0x97 dig_P5 [7:0] / [15:8] signed short
        .dig_P6 = signed_field(le16(tp + 16), 0x8000),  // 0x98 / 0x99 dig_P6 [7:0] / [15:8] signed short
        .dig_P7 = signed_field(le16(tp + 18), 0x8000),  // 0x9A / 0x9B dig_P7 [7:0] / [15:8] signed short
        .dig_P8 = signed_field(le16(tp + 20), 0x8000),  // 0x9C / 0x9D dig_P8 [7:0] / [15:8] signed short
        .dig_P9 = signed_field(le16(tp + 22), 0x8000),  // 0x9E / 0x9F dig_P9 [7:0] / [15:8] signed short
        .dig_H1 = tp[25],                               // 0xA1 dig_H1 [7:0] unsigned char
        .dig_H2 = signed_field(le16(h  +  0), 0x8000),  // 0xE1 / 0xE2 dig_H2 [7:0] / [15:8] signed short
        .dig_H3 = h[2],                                 // 0xE3 dig_H3 [7:0] unsigned char
        .dig_H4 = signed_field((uint16_t)h[3] << 4 | (h[4] & 0x0F), 0x800), // 0xE4 / 0xE5[3:0] dig_H4 [11:4] / [3:0] signed short
        .dig_H5 = signed_field((uint16_t)h[5] << 4 | (h[4] >> 4), 0x800),   // 0xE5[7:4] / 0xE6 dig_H5 [3:0] / [11:4] signed short
        .dig_H6 = (int8_t)signed_field(h[6], 0x80),                         // 0xE7 dig_H6 signed char
    };
    return true;

    /// ТЕОРИЯ п4.2.3 ///
    //  dig_H1 лежит в 0xA1, то есть в байте с индексом 25 первого блока, 
    //  а байт 0xA0 не используется. 
    //  В 0xE5 младшие четыре бита принадлежат dig_H4, старшие четыре dig_H5.
}


// Проверить ID. Требует успешной init, сохраняет ready.
bme280_status_t bme280_check_id(bme280_t *sensor) {
    // Проверка на корректность сенсора (аргумента)
    if (sensor == NULL)       return BME280_BAD_ARGUMENT;
    // Проверка на инициализацию прибора
    if (!sensor->_init)       return BME280_NOT_INITIALIZED;
    // Проверка на корректность функции чтения (аргумента)
    if (sensor->read == NULL) return BME280_BAD_ARGUMENT;
    // Проверка ID подключенного устройства
    return check_id(sensor);

    /// ТЕОРИЯ п4.2.1 ///
    //  Каждая публичная функция драйвера сначала проверяет sensor. 
    //  Если контекст равен NULL, она возвращает BME280_BAD_ARGUMENT. 
    //  Все функции, кроме bme280_init(), затем проверяют _init 
    //  и при сброшенном признаке возвращают BME280_NOT_INITIALIZED.
}

// Проверить ID, сбросить датчик, считать коэффициенты и настроить каналы.
bme280_status_t bme280_init(bme280_t *sensor) {
    // Проверка на корректность сенсора (аргумента)
    if (sensor == NULL)       return BME280_BAD_ARGUMENT;
    // сбросить _init и ready
    sensor->_init = false;
    sensor->ready = false;
    // Проверка на корректность функции чтения (аргумента)
    if (sensor->read == NULL) return BME280_BAD_ARGUMENT;
    // Проверка на корректность функции записи (аргумента)
    if (sensor->write == NULL) return BME280_BAD_ARGUMENT;
    // Проверка на корректность функции времени (аргумента)
    if (sensor->time_us == NULL) return BME280_BAD_ARGUMENT;
    // Проверка на корректность адреса интерфейса (аргумента)
    if (sensor->interface == NULL) return BME280_BAD_ARGUMENT;

    // Проверка ID подключенного устройства
    bme280_status_t status = check_id(sensor);
    
    // при BME280_IO_ERROR и заданной log вывести «Не удалось прочитать регистр ID»
    if (status == BME280_IO_ERROR) {
        // При NULL драйвер пропускает вывод диагностики.
        if (sensor->log) sensor->log(sensor->interface, "Не удалось прочитать регистр ID");
    }

    // при ошибке проверки ID сразу вернуть её статус
    if (status != BME280_OK) return status;

    // при успешной проверке ID продолжить с обоими признаками сброшенными
    // записать SOFT_RESET в REG_RESET через write_byte()
    if (!write_byte(sensor, REG_RESET, SOFT_RESET)) return BME280_IO_ERROR;

    // дождаться готовности через wait_ready(sensor, true), при ошибке вернуть её статус
    status = wait_ready(sensor, true);
    if (status != BME280_OK) return status;

    // Прочитать настройки калибровки датчика
    bme280_calibration_t calibration;
    if (!read_calibration(sensor, &calibration)) return BME280_IO_ERROR;

    // записать 0x00 в REG_CONFIG, OSRS_X1 в REG_CTRL_HUM и CTRL_MEAS_X1 в REG_CTRL_MEAS
    // при любом неудачном обмене вернуть BME280_IO_ERROR
    if (!write_byte(sensor, REG_CONFIG   , 0x00        )) return BME280_IO_ERROR;
    if (!write_byte(sensor, REG_CTRL_HUM , OSRS_X1     )) return BME280_IO_ERROR;
    if (!write_byte(sensor, REG_CTRL_MEAS, CTRL_MEAS_X1)) return BME280_IO_ERROR;

    // Сохранить калибровочные настройки
    sensor->calibration = calibration;

    // установить _init только при BME280_OK
    if (status == BME280_OK) {
        sensor->_init = true;
        sensor->ready = true;
    }

    // Вернуть статус
    return status;

    /// ТЕОРИЯ п4.2.1 ///
    //  В первом задании bme280_init() только проверяет ID. 
    //  Сброс и настройку каналов вы добавите в п4.2.2, 
    //  а чтение заводских коэффициентов — в п4.2.3.

    /// ТЕОРИЯ п4.2.2 ///
    //  Установите _init и ready после успешной настройки всех каналов. 
    //  Запись CTRL_MEAS_X1 оставляет датчик в режиме сна. 
    //  Заводские коэффициенты понадобятся при переводе отсчётов в физические величины. 
    //  Чтение этих регистров добавите в п4.2.3, шаг 1.
}

// Прочитать регистр или блок. Требует успешной init, сохраняет ready.
bme280_status_t bme280_read_reg(bme280_t *sensor, uint8_t reg, uint8_t *buffer, size_t length) {
    // проверить sensor и _init, как в bme280_check_id()
    // проверить read, buffer и условие 1 <= length <= 0x100 - reg
    // вернуть BME280_OK после полного чтения, иначе BME280_IO_ERROR

    // Проверка на корректность сенсора (аргумента)
    if (sensor == NULL)       return BME280_BAD_ARGUMENT;
    // Проверка на инициализацию прибора
    if (!sensor->_init)       return BME280_NOT_INITIALIZED;
    // Проверка на корректность функции чтения (аргумента)
    if (sensor->read == NULL) return BME280_BAD_ARGUMENT;
    // Проверка буфера
    if (buffer == NULL)       return BME280_BAD_ARGUMENT;
    // Проверка длины буфера: условие 1 <= length <= 0x100 - reg
    if (length < 1 || length > 0x100 - reg) return BME280_BAD_ARGUMENT;

    // Проверка ID подключенного устройства
    bme280_status_t status = check_id(sensor);
    if (status != BME280_OK) return status;

    // Функция Чтения в буфер (обратный вызов)
    if (!sensor->read(sensor->interface, reg, buffer, length)) return BME280_IO_ERROR;

    // Вернуть статус
    return status;
}

// Записать один байт. Требует успешной init.
bme280_status_t bme280_write_reg(bme280_t *sensor, uint8_t reg, uint8_t value) {
    // проверить sensor и _init
    // если write не задана, вернуть BME280_BAD_ARGUMENT
    // сбросить ready перед попыткой записи
    // вернуть BME280_OK после write_byte(), иначе BME280_IO_ERROR

    // Проверка на корректность сенсора (аргумента)
    if (sensor == NULL)       return BME280_BAD_ARGUMENT;
    // Проверка на инициализацию прибора
    if (!sensor->_init)       return BME280_NOT_INITIALIZED;
    // Проверка на корректность функции записи (аргумента)
    if (sensor->write == NULL) return BME280_BAD_ARGUMENT;

    // Проверка ID подключенного устройства
    bme280_status_t status = check_id(sensor);
    if (status != BME280_OK) return status;

    // сбросить ready перед попыткой записи
    sensor->ready = false;

    // Функция Записи в буфер (обратный вызов)
    if (!write_byte(sensor, reg, value)) return BME280_IO_ERROR;

    // Вернуть статус
    return status;
}

// Какие-то битовые операции
static uint32_t read_adc20(const uint8_t *bytes) {
    return (uint32_t)bytes[0] << 12 | (uint32_t)bytes[1] << 4 | bytes[2] >> 4;
}

// Запустить разовое измерение, дождаться готовности и прочитать отсчёты. Отсчёты одного измерения в кодах АЦП
bme280_status_t bme280_measure_raw(bme280_t *sensor, bme280_raw_t *out) {
    // проверить sensor и _init
    // проверить out, ready, read, write и time_us

    // Проверка на корректность сенсора (аргумента)
    if (sensor == NULL)         return BME280_BAD_ARGUMENT;
    // Проверка на инициализацию прибора
    if (!sensor->_init)         return BME280_NOT_INITIALIZED;
    // Проверка на корректность функции чтения (аргумента)
    if (sensor->read == NULL)   return BME280_BAD_ARGUMENT;
    // Проверка на корректность функции записи (аргумента)
    if (sensor->write == NULL)  return BME280_BAD_ARGUMENT;
    // Проверка на корректность функции времени (аргумента)
    if (sensor->time_us == NULL) return BME280_BAD_ARGUMENT;
    // Проверка на готовность прибора к работе
    if (!sensor->ready)         return BME280_BAD_ARGUMENT;
    // Проверка на корректность out (аргумента)
    if (out == NULL)            return BME280_BAD_ARGUMENT;

    // Сбросить ready
    sensor->ready = false;

    // записать CTRL_MEAS_X1 | MODE_FORCED в REG_CTRL_MEAS
    if (!write_byte(sensor, REG_CTRL_MEAS, CTRL_MEAS_X1 | MODE_FORCED)) return BME280_IO_ERROR;

    // дождаться окончания через wait_ready(sensor, false), при ошибке вернуть её статус
    bme280_status_t status = wait_ready(sensor, false);
    if (status != BME280_OK) return status;

    // Буфер с данными одного измерения
    uint8_t buffer[8];

    // прочитать с REG_DATA в buffer одним вызовом read, передав sensor->interface
    // при сбое чтения вернуть BME280_IO_ERROR
    // Функция Чтения в буфер (обратный вызов)
    if (!sensor->read(sensor->interface, REG_DATA, buffer, sizeof(buffer))) return BME280_IO_ERROR;

    // Сохраняем данные в цифрах датчика
    *out = (bme280_raw_t){
        .pressure = read_adc20(buffer),
        .temperature = read_adc20(buffer + 3),
        .humidity = (uint16_t)((uint16_t)buffer[6] << 8 | buffer[7]),
    };

    // Установить ready
    sensor->ready = true;
    // Вернуть успех
    return BME280_OK;

    /// ТЕОРИЯ п4.2.2 ///
    //  В блоке сначала идут три байта давления, затем три байта температуры и два байта влажности. 
    //  Отсчёт давления и температуры занимает 20 битов, поэтому последний полубайт третьего байта отбрасывается. 
    //  Влажность складывается из двух полных байтов со старшим первым. 
    //  При ошибке ready остаётся сброшенным, а *out не меняется. 
    //  Для нового измерения нужна bme280_init().
}

// Логика компенсации температуры
static int32_t compensate_temperature(uint32_t adc, const bme280_calibration_t *cal, int32_t *t_fine) {
    int64_t linear_delta = (int64_t)(adc >> 3) - 2 * cal->dig_T1;
    int64_t quadratic_delta = (int64_t)(adc >> 4) - cal->dig_T1;
    int64_t linear = (linear_delta * cal->dig_T2) >> 11;
    int64_t quadratic = (quadratic_delta * quadratic_delta) >> 12;
    quadratic = (quadratic * cal->dig_T3) >> 14;

    *t_fine = (int32_t)(linear + quadratic);

    // Результат Bosch в сотых долях °C. (#### -> ##.##)
    int32_t temperature_centi_c = (*t_fine * 5 + 128) >> 8;

    // Поле temperature_centi_c использует те же единицы.
    return temperature_centi_c;

    /// ТЕОРИЯ п4.2.3 ///
    //  Функция возвращает температуру и записывает промежуточное значение t_fine по указателю. 
    //  Оно нужно для расчёта давления и влажности того же измерения.
}

// /// TEST ///
// // Временная функция для перевода числа в строку
// #include <stdlib.h>
// #include <stdio.h>
// static char buffer[100];
// static char* int_to_char(int num) {
//     sprintf(buffer, "%d", num); // Преобразует число в строку в буфере
//     return buffer;
// }


// Логика компенсации давления
static uint32_t compensate_pressure(uint32_t adc, int32_t t_fine, const bme280_calibration_t *cal, bme280_t *sensor) {
    // sensor->log(sensor->interface, "----");
    // sensor->log(sensor->interface, "dig_T1"); sensor->log(sensor->interface, int_to_char(cal->dig_T1));
    // sensor->log(sensor->interface, "dig_T2"); sensor->log(sensor->interface, int_to_char(cal->dig_T2));
    // sensor->log(sensor->interface, "dig_T3"); sensor->log(sensor->interface, int_to_char(cal->dig_T3));
    // sensor->log(sensor->interface, "dig_P1"); sensor->log(sensor->interface, int_to_char(cal->dig_P1));
    // sensor->log(sensor->interface, "dig_P2"); sensor->log(sensor->interface, int_to_char(cal->dig_P2));
    // sensor->log(sensor->interface, "dig_P3"); sensor->log(sensor->interface, int_to_char(cal->dig_P3));
    // sensor->log(sensor->interface, "dig_P4"); sensor->log(sensor->interface, int_to_char(cal->dig_P4));
    // sensor->log(sensor->interface, "dig_P5"); sensor->log(sensor->interface, int_to_char(cal->dig_P5));
    // sensor->log(sensor->interface, "dig_P6"); sensor->log(sensor->interface, int_to_char(cal->dig_P6));
    // sensor->log(sensor->interface, "dig_P7"); sensor->log(sensor->interface, int_to_char(cal->dig_P7));
    // sensor->log(sensor->interface, "dig_P8"); sensor->log(sensor->interface, int_to_char(cal->dig_P8));
    // sensor->log(sensor->interface, "dig_P9"); sensor->log(sensor->interface, int_to_char(cal->dig_P9));
    // sensor->log(sensor->interface, "dig_H1"); sensor->log(sensor->interface, int_to_char(cal->dig_H1));
    // sensor->log(sensor->interface, "dig_H2"); sensor->log(sensor->interface, int_to_char(cal->dig_H2));
    // sensor->log(sensor->interface, "dig_H3"); sensor->log(sensor->interface, int_to_char(cal->dig_H3));
    // sensor->log(sensor->interface, "dig_H4"); sensor->log(sensor->interface, int_to_char(cal->dig_H4));
    // sensor->log(sensor->interface, "dig_H5"); sensor->log(sensor->interface, int_to_char(cal->dig_H5));
    // sensor->log(sensor->interface, "dig_H6"); sensor->log(sensor->interface, int_to_char(cal->dig_H6));
    // sensor->log(sensor->interface, "====");


    int64_t temperature_offset = (int64_t)t_fine - 128000;
    int64_t temperature_squared = temperature_offset * temperature_offset;
    // sensor->log(sensor->interface, "t_fine");
    // sensor->log(sensor->interface, int_to_char(t_fine));
    // sensor->log(sensor->interface, "temperature_offset");
    // sensor->log(sensor->interface, int_to_char(temperature_offset));
    // sensor->log(sensor->interface, "temperature_squared");
    // sensor->log(sensor->interface, int_to_char(temperature_squared));

    int64_t offset = temperature_squared * cal->dig_P6;
    // sensor->log(sensor->interface, "offset");
    // sensor->log(sensor->interface, int_to_char(offset));
    offset += temperature_offset * cal->dig_P5 * (1LL << 17);
    // sensor->log(sensor->interface, int_to_char(offset));
    offset += cal->dig_P4 * (1LL << 35);
    // sensor->log(sensor->interface, int_to_char(offset));

    int64_t divisor = (temperature_squared * cal->dig_P3) >> 8;
    // sensor->log(sensor->interface, "divisor");
    // sensor->log(sensor->interface, int_to_char(divisor));
    divisor += temperature_offset * cal->dig_P2 * (1LL << 12);
    // sensor->log(sensor->interface, int_to_char(divisor));
    divisor = (((1LL << 47) + divisor) * cal->dig_P1) >> 33;
    // sensor->log(sensor->interface, int_to_char(divisor));
    if (divisor == 0)
        return 0;

    int64_t pressure = (1LL << 20) - adc;
    // sensor->log(sensor->interface, "pressure");
    // sensor->log(sensor->interface, int_to_char(pressure));
    pressure = ((pressure * (1LL << 31) - offset) * 3125) / divisor;
    // sensor->log(sensor->interface, int_to_char(pressure));

    int64_t scaled_pressure = pressure >> 13;
    // sensor->log(sensor->interface, "scaled_pressure");
    // sensor->log(sensor->interface, int_to_char(scaled_pressure));
    int64_t quadratic = (cal->dig_P9 * scaled_pressure * scaled_pressure) >> 25;
    // sensor->log(sensor->interface, "quadratic");
    // sensor->log(sensor->interface, int_to_char(quadratic));
    int64_t linear = (cal->dig_P8 * pressure) >> 19;
    // sensor->log(sensor->interface, "linear");
    // sensor->log(sensor->interface, int_to_char(linear));

    // Результат Bosch в формате Q24.8. Значение 256 соответствует 1 Па.
    uint32_t pressure_q24_8 = (uint32_t)(((pressure + quadratic + linear) >> 8) + cal->dig_P7 * 16);
    // sensor->log(sensor->interface, "pressure_q24_8");
    // sensor->log(sensor->interface, int_to_char(pressure_q24_8));

    // Переводим в целые паскали. Половина делителя нужна для округления.
    return (uint32_t)(((uint64_t)pressure_q24_8 + 128) / 256);

    /// ТЕОРИЯ п4.2.3 ///
    //  Сначала вычисляем поправку смещения и делитель с учётом температуры. 
    //  После деления добавляем поправки к самому давлению. 
    //  Функция возвращает целые паскали.
}

// Логика компенсации влажности
static uint32_t compensate_humidity(uint16_t adc, int32_t t_fine, const bme280_calibration_t *cal) {
    int64_t temperature_offset = (int64_t)t_fine - 76800;
    int64_t adjusted_adc = (int64_t)adc * (1LL << 14);
    adjusted_adc -= cal->dig_H4 * (1LL << 20);
    adjusted_adc -= cal->dig_H5 * temperature_offset;
    adjusted_adc = (adjusted_adc + 16384) >> 15;

    int64_t factor_h6 = (temperature_offset * cal->dig_H6) >> 10;
    int64_t factor_h3 = ((temperature_offset * cal->dig_H3) >> 11) + 32768;
    int64_t gain = (factor_h6 * factor_h3) >> 10;
    gain = ((gain + 2097152) * cal->dig_H2 + 8192) >> 14;

    int64_t humidity = adjusted_adc * gain;
    int64_t scaled_humidity = humidity >> 15;
    int64_t quadratic = (((scaled_humidity * scaled_humidity) >> 7) * cal->dig_H1) >> 4;
    humidity -= quadratic;

    const int64_t humidity_max = 100LL << 22;
    if (humidity < 0)
        humidity = 0;
    if (humidity > humidity_max)
        humidity = humidity_max;

    // Результат Bosch в формате Q22.10. Значение 1024 соответствует 1 %RH.
    uint32_t humidity_q22_10 = (uint32_t)(humidity >> 12);

    // Переводим в тысячные доли %RH и округляем.
    return (humidity_q22_10 * 1000 + 512) / 1024;

    /// ТЕОРИЯ п4.2.3 ///
    //  Поправляем отсчёт с учётом температуры, 
    //  умножаем его на коэффициент и вычитаем квадратичную поправку. 
    //  Затем ограничиваем результат диапазоном 0–100 %RH 
    //  и переводим его в тысячные доли %RH.

    /// ТЕОРИЯ п4.2.3 ///
    //  Из практики
    //  Формулы Bosch дают сотые доли градуса, давление в Q24.8 и влажность в Q22.10. 
    //  Когда мы разрабатываем драйвер, то сами выбираем, в каких единицах он отдаёт результат. 
    //  Для нашего прибора удобны сотые доли °C, целые паскали и тысячные доли %RH.

    /// ТЕОРИЯ п4.2.3 ///
    //  В документации Bosch некоторые знаковые значения сдвигаются влево. 
    //  Здесь они умножаются на степень двойки, например cal->dig_P4 * (1LL << 35), 
    //  поскольку сдвиг влево отрицательного числа в C не определён. 
    //  Промежуточные вычисления идут в int64_t. 
    //  Сдвиги вправо знаковых чисел используют арифметический сдвиг GCC. 
    //  При переводе давления в паскали значение приводится к uint64_t 
    //      до прибавления 128, чтобы сумма не переполнилась.
}

// Запустить одно новое измерение и применить коэффициенты экземпляра. Компенсированные значения одного измерения.
bme280_status_t bme280_measure(bme280_t *sensor, bme280_sample_t *out) {
    // проверить sensor и _init

    // Проверка на корректность сенсора (аргумента)
    if (sensor == NULL)       return BME280_BAD_ARGUMENT;
    // Проверка на инициализацию прибора
    if (!sensor->_init)       return BME280_NOT_INITIALIZED;
    // Проверка на корректность структуры с результатами (куда складывать)
    if (out    == NULL)       return BME280_BAD_ARGUMENT;

    // Структура с результатами в кодах АЦП
    bme280_raw_t raw;

    // вызвать bme280_measure_raw() один раз, при ошибке вернуть её статус
    bme280_status_t status = bme280_measure_raw(sensor, &raw);
    if (status != BME280_OK) return status;

    // ссылка на калибровочные коэффициенты
    const bme280_calibration_t *cal = &sensor->calibration;
    // Промежуточное значение температуры, необходимо для давления и влажности 
    int32_t t_fine;
    // Вычисление температуры
    int32_t  temperature_centi_c = compensate_temperature(raw.temperature, cal, &t_fine);
    // Вычисление давления
    uint32_t pressure_pa        = compensate_pressure(raw.pressure, t_fine, cal, sensor);
    // Вычисление влажности
    uint32_t humidity_milli_pct = compensate_humidity(raw.humidity, t_fine, cal);

    // Заполнение результата + вычисление давления и влажности
    *out = (bme280_sample_t){
        .temperature_centi_c = temperature_centi_c,
        .pressure_pa         = pressure_pa,
        .humidity_milli_pct  = humidity_milli_pct,
    };
    // Все хорошо
    return BME280_OK;

    /// ТЕОРИЯ п4.2.3 ///
    //  Три величины берутся из одного набора отсчётов и одного t_fine. 
    //  Сначала вычислите t_fine по отсчёту температуры. 
    //  Затем передайте его в формулы давления и влажности вместе с их отсчётами. 
    //  *out заполняется только после успешного измерения, 
    //  поэтому при ошибке прежний результат сохраняется.
}











