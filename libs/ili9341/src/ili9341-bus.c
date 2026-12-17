#include "ili9341/ili9341-bus.h"

/// ТЕОРИЯ /// п4.3.1 ///
//  Общая функция begin_command опускает CS и D/C, 
//  отправляет байт команды и поднимает CS при короткой записи.
void ili9341_bus_end(const ili9341_bus_t *bus) {
    bus->cs->set(bus->cs->context, true);
}

// Передать данные по шине
bool ili9341_bus_write_data(const ili9341_bus_t *bus, const uint8_t *data, size_t size) {
    return bus->spi->write(bus->spi->context, data, size) == size;
}

static bool begin_command(const ili9341_bus_t *bus, uint8_t command) {
    // Начать передачу
    bus->cs->set(bus->cs->context, false);
    // Передается команда
    bus->dc->set(bus->dc->context, false);
    if (ili9341_bus_write_data(bus, &command, 1))
        return true;

    // Передача завершена cs - up
    ili9341_bus_end(bus);
    return false;
}

// Передать команду по шине
bool ili9341_bus_begin_write(const ili9341_bus_t *bus, uint8_t command) {
    if (!begin_command(bus, command))
        return false;

    // Передача команды завершена (дальше данные)
    bus->dc->set(bus->dc->context, true);
    return true;
}


bool ili9341_bus_write_command(const ili9341_bus_t *bus, uint8_t command, const uint8_t *data, size_t size) {
    // В ili9341_bus_write_command при записи без параметров вызовите begin_command 
    //  и закончите транзакцию через ili9341_bus_end. Если есть данные, 
    //  используйте ili9341_bus_begin_write, 
    //  передайте буфер через ili9341_bus_write_data 
    //  и поднимите CS перед возвратом результата.

    if (data == NULL)
    {
        // при записи без параметров вызовите begin_command
        if (!begin_command(bus, command))
            return false;

        // и закончите транзакцию через ili9341_bus_end
        ili9341_bus_end(bus);
        return true;
    }
    else
    {
        // если есть данные, используйте ili9341_bus_begin_write
        if (!ili9341_bus_begin_write(bus, command))
            return false;

        /// ERROR STASY /// При size > 1 (исправил текст ниже)

        // передайте буфер через ili9341_bus_write_data
        bool res = ili9341_bus_write_data(bus, data, size);

        // и поднимите CS перед возвратом результата
        ili9341_bus_end(bus);
        return res;
    }
}

bool ili9341_bus_read_command(const ili9341_bus_t *bus, uint8_t command, uint8_t *buffer, size_t length) {
    // В ili9341_bus_read_command вызовите begin_command. 
    //  После успешной записи поднимите D/C и прочитайте указанный объём данных через bus->spi->read. 
    //  CS остаётся активным между командой и чтением. 
    //  Поднимите CS и верните результат сравнения числа прочитанных байтов с запрошенным.
    
    // вызовите begin_command
    if (!begin_command(bus, command))
        return false;

    // После успешной записи поднимите D/C
    bus->dc->set(bus->dc->context, true);

    // и прочитайте указанный объём данных через bus->spi->read
    size_t read_length = bus->spi->read(bus->spi->context, buffer, length);

    // поднимите CS
    ili9341_bus_end(bus);

    // и верните результат сравнения числа прочитанных байтов с запрошенным
    return read_length == length;
}