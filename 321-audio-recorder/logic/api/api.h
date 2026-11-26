// api.h // заголовочный файл протокола api
//Защита от повторного включения (англ. include guard) 
#pragma once

// заголовочный файл протокола обмена текстовыми командами
#include "stdio-text-protocol/stdio-text-protocol.h"
// заголовочный файл задачи телеметрии
#include "telemetry-task/telemetry-task.h"
// заголовочный файл задача потока: забирает у platform заполненные буферы
#include "stream-task/stream-task.h"


// проверяет команду в том порядке, который разобран в т2.3.8
void api_handle(const command_t *command);

// Печатает команду (command != NULL)
void api_print_debug_command(const command_t *command);

// печатает запись телеметрии строкой tm: <время, мкс> <напряжение, В> <температура, °C>
void api_print_telemetry(const telemetry_record_t *record);

// функция, отправляет кадр в поток через usb
// header - заголовок, data - набор данных, bytes - длина данных в байтах
void api_send_frame(const stream_header_t *header, const uint8_t *data, uint32_t bytes);
