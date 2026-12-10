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

// Перечисляемый тип трех фаз кадра по протоколу spi
static enum {   SPI_COMMAND,    // Название команды
                SPI_DATA,       // Получение данных
                SPI_DONE        // Передача завершена
            } spi_phase;    // Название перечисляемого типа

// Номер регистра ведомого
static uint8_t spi_register;
// Флаг - идет чтение
static bool spi_reading;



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

// Управление приемом по протоколу spi
static void handle_spi_byte(uint8_t byte) {
    switch (spi_phase) {
    case SPI_COMMAND:
        spi_register = byte & 0x7F;
        spi_reading = (byte & 0x80) != 0;
        if (spi_reading)         {
            platform_spi_slave_reply(read_register(spi_register));
        } else {
            platform_spi_slave_reply(0x00);
        }
        spi_phase = SPI_DATA;
        break;
    case SPI_DATA:
        if (!spi_reading) {
            write_register(spi_register, byte);
        }
        spi_phase = SPI_DONE;
        break;
    case SPI_DONE:
        break;
    }

    /// ТЕОРИЯ /// п4.1.5 //
    //  Добавьте handle_spi_byte() и замените slave_device_handle() блоком ниже. 
    //  В фазе команды старший бит задаёт чтение, младшие семь выбирают регистр. 
    //  При чтении ведущий тактирует подготовленный ответ. 
    //  При записи ведомый применяет второй байт. 
    //  Когда CS снова высокий, ведомый сбрасывает очереди и ждёт новый кадр.
}

// Запускает задачи ведомог устройства
void slave_device_init(void) {
    // Инициализация ведомого (номер регистра + две функции обратного вызова)
    platform_slave_init(SLAVE_I2C_ADDRESS, read_register, write_register);
    // // Замер времени
    // last_change = platform_time_ms();
}

// Управление прибором при приеме по протоколу spi
void slave_device_handle(void) {
    uint8_t byte;
    while (platform_spi_slave_receive(&byte)) {
        handle_spi_byte(byte);
    }

    if (spi_phase != SPI_COMMAND && !platform_spi_slave_selected()) {
        // Новый кадр начинается с пустых очередей, даже после обрыва.
        platform_spi_slave_reset();

        spi_phase = SPI_COMMAND;
    }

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

    // Нихрена не понял. Слишком сложная херня и ни одного комментария ни в практике, ни в теории, ни в коде

    /// ТЕОРИЯ /// п4.1.5 //
    //  Ведомый опрашивает очередь SPI1 в суперцикле ядра 1. 
    //  Для чтения ведущий оставляет между байтами 100 мкс. 
    //  Аргумент 0x64 задаёт эту паузу в микросекундах. 
    //  Так ведомый успевает поместить ответ в очередь при низком CS.
}




// Сменить переменную _Atomic uint8_t led_state, отвечающую за второй светодиод
void slave_led_state_set(bool on) {
    // Защищенный доступ к переменной led_state при мультизадачности
    atomic_store_explicit(&led_state, on, memory_order_relaxed);
    // Включить второй светодиод
    platform_led_2_set(atomic_load_explicit(&led_state, memory_order_relaxed) != 0);
}