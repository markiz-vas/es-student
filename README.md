# es-student 
Репозиторий по обучению "Встраиваемые системы". МФТИ, Команда "ant-lab" 
2026-08-27 Выполнил все проверки 1.1.1-1.1.5, Проверки в ГитХаб прошли. Секрет добавлен. 
2026-09-07 Создан проект blink, где запуск встроенного светодиода на плате Pico W. 
2026-09-11 Выполнил все проверки 1.2.1-1.2.3, Проверки в ГитХаб прошли. 
2026-09-12 Разобрался как работают ветки. 
2026-09-12 Доработал проект blink на плате Pico W (По Кнопке переключение светодиодов).
2026-09-27 Закончил разбираться с памятью устройства (практика 2.1.3)
2026-09-28 Закончил разбираться с памятью устройства (практика 2.1.4)
2026-10-12 Первое задание с часами (практика 2.2.1)
2026-10-12 Второе задание с часами (практика 2.2.2) (удалены команды со сменой светодиода по кнопке или через консоль, добавлено мигание светодиода по таймеру)
2026-10-14 Третье задание с часами (практика 2.2.3) (Вычисление Пи - суммирует ряд Лейбница)
2026-10-14 Четв.  задание с часами (практика 2.2.4) (Профилирование. Длительность суперцикла)
2026-10-18 Пятое  задание с часами (практика 2.2.5) (Частота ядра)
2026-10-25 з2.3 Архитектура ВПО (п2.3.1 Протокол и API) (Создание проекта по ТЗ)
2026-11-01 з2.3 Архитектура ВПО (п2.3.1 Протокол и API) (stdio_text_protocol)
2026-11-01 з2.3 Архитектура ВПО (п2.3.1 Протокол и API) (api.h, api.c, api-callbacks.c, api-commands.h)
2026-11-01 з2.3 Архитектура ВПО (п2.3.2 Задача светодиода) (led-task.h, led-task.c)
2026-11-01 з2.3 Архитектура ВПО (п2.3.3 Кнопка без ожидания) (button-task.h, button-task.c)
2026-11-03 з2.3 Архитектура ВПО (п2.3.4 Расчёт по шагам) (pi-task.h, pi-task.c)
2026-11-04 з2.3 Архитектура ВПО (п2.3.5 Данные вместо печати) (device_info, project_info, profiling, profiling_reset)
2026-11-04 з2.3 Архитектура ВПО (п2.3.6 Библиотеки) (libs: device, firmware, logging, profiling, stdio-text-protocol, systime)
2026-11-04 з2.3 Архитектура ВПО (п2.3.7 Железо и логика) (platform.c, platform.h, logic) [error]
2026-11-12 з2.3 Архитектура ВПО (п2.3.7 Железо и логика) (platform.c, platform.h, lib_platform) [lib_logic, led-task, pi-task, button-task, api, no_led_in_button-task, no_sdk_in_main]
2026-11-12 з2.3 Архитектура ВПО (п2.3.8 Приёмка прибора) (python check-2-3-8.py)
2026-11-13 з2.3 Архитектура ВПО (п2.3.9 Изменение требований) (no_lib_firmware, 239-two-buttons, platform_button_t, button_info_t, button_led_task_next_period)
2026-11-15 з2.3 Архитектура ВПО (п2.3.9д Долгое нажатие) (long_press, enum_count, LED_PERIODS_COUNT, BUTTONS_COUNT)
2026-11-16 з3.1 Управление периферией (п3.1.1 Измерение напряжения) (adc_gpio_init, platform_voltage_read, get_voltage)
2026-11-17 з3.1 Управление периферией (п3.1.2 Измерение температуры) (platform_temp_read, get_temp) 
2026-11-17 з3.1 Управление периферией (п3.1.3 Телеметрия измерений) (logic/telemetry-task, tm_start [<period_ms>], tm_stop)
2026-11-17 з3.1 Управление периферией (п3.1.4 Считывание данных в Python) (get_telemetry.py, telemetry.csv, telemetry.png)
2026-11-17 з3.1 Управление периферией (п3.1.5 Исследование RC-цепи) (τ = R·C, charge_on, charge_off, rc.py, rc.csv, rc.png и rc.log)
2026-11-22 з3.2 Периферия памяти и времени (п3.2.1 Индикатор записи) (add_repeating_timer_ms(), repeating_timer_t, timer_blink_start, timer_blink_stop)
2026-11-22 з3.2 Периферия памяти и времени (п3.2.2 Захват по таймеру) (platform_capture_t, platform_adc_busy, platform_capture_start, platform_capture_done, platform_capture_get, cmd_cap_start, cmd_cap_dump)
2026-11-23 з3.2 Периферия памяти и времени (п3.2.3 Захват блока через DMA) (platform_block_start, platform_block_done, platform_block_samples, platform_block_time_us, print_dma_cap, cmd_dma_cap, dma_cap)
2026-11-25 з3.2 Периферия памяти и времени (п3.2.4 Поток с двойной буферизацией) (platform_stream_start, platform_stream_stop, platform_stream_next, platform_stream_release, platform_stream_overruns, platform_write, on_stream_buffer)
2026-11-26 з3.2 Периферия памяти и времени (п3.2.4 Поток с двойной буферизацией) (stream-task, stream_state_t, stream_header_t, stream_task_callback_t, stream_task_init, stream_task_handle, api_send_frame, STOPWATCH_STREAM, stream_start, stream_stop)
2026-11-29 з3.2 Периферия памяти и времени (п3.2.5 Запись испытательного сигнала) (platform_tone_set, cmd_generate_tone <tone_hz>)
2026-11-30 з3.2 Периферия памяти и времени (п3.2.6 Сторожевой таймер) (platform_watchdog_enable, platform_watchdog_feed, platform_watchdog_caused_reset, hang, wdt_enable, reset_reason, <timeout_ms> = 20ms - потеря двух буферов (16.3мс - самая длинная итерация суперцикла))
2026-11-30 з3.2 Периферия памяти и времени (п3.2.7 Запись звука) (platform_adc_volts, block_stats, print_mic_bias, print_mic_level, cmd_mic_bias, cmd_mic_level, recording.wav)
2026-12-02 з3.2 Периферия памяти и времени (п3.2.7д Запись в 8 бит) (adc_free_running(bool bits8), if (bits8)  channel_config_set_transfer_data_size(&cfg, DMA_SIZE_8 );)
2026-12-02 з3.3 Периферия ввода вывода (п3.3.1 Драйверы линии) (331_uart, edge-task/edge-task.h, edge-task.c)
2026-12-03 з3.3 Периферия ввода вывода (п3.3.2 Петля и перемычка) (uart-task/uart-task.h, uart-task.c, loop, echo, cmd_loop, cmd_echo)
2026-12-04 з3.3 Периферия ввода вывода (п3.3.3 Два модуля и допуск скорости) (uart_set_baudrate(), uart_set_format(), cmd_link, cmd_baud_shift, cmd_text, cmd_parity)
2026-12-04 з3.3 Периферия ввода вывода (п3.3.4 Приём блока 64 байта) (uart_set_irqs_enabled, platform_uart_rx_irq_set, cmd_block)
2026-12-06 з3.3 Периферия ввода вывода (п3.3.5 Осциллограмма линии UART) (block-task 3.2.3, platform_block_start, adc_set_clkdiv(0); PLATFORM_SAMPLE_RATE_HZ 500000)
2026-12-06 з3.3 Периферия ввода вывода (п3.3.5 Осциллограмма линии UART) (print_scope_rx, print_scope, cmd_scope, scope-3-3-5.png)
2026-12-06 з4.1 Внешняя периферия микроконтроллера (п4.1.1 Ведущий I²C) (411-i2c-spi, CMakeLists.txt, platform_i2c_write, i2c_read_timeout_us)
2026-12-06 з4.1 Внешняя периферия микроконтроллера (п4.1.1 Ведущий I²C) (hex_digit, read_byte, read_address, cmd_i2c_read_reg, cmd_i2c_write_reg)
2026-12-08 з4.1 Внешняя периферия микроконтроллера (п4.1.1 Ведущий I²C) (BME/BMP280 по адресу 0x76 в регистре 0xD0 хранится значение 0x58 вместо 0x60 - проверка не проходит)
2026-12-09 з4.1 Внешняя периферия микроконтроллера (п4.1.2 Ведущий SPI) (platform_spi_write, platform_spi_read, read_cs, cmd_spi_read, cmd_spi_write)
2026-12-09 з4.1 Внешняя периферия микроконтроллера (п4.1.3 Ведомое устройство на втором ядре) (pico_multicore, slave_core, platform_start_core1, platform_led_2_set, platform_slave_init, platform_time_ms, slave_device_init, slave_device_handle)

