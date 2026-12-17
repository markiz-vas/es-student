#include "ili9341/ili9341-driver.h"

// // ТЕСТ //
// #include <stdio.h>

// Коды упрвления для дисплея
#define ILI9341_RDDMADCTL 0x0B
#define ILI9341_MADCTL 0x36
#define ILI9341_RDID4 0xD3
#define ILI9341_READ_INDEX 0xD9
#define ILI9341_ID_FIRST_INDEX 0x12

// Макросы для преобразования цвета и координат
#define ILI9341_SLPOUT 0x11
#define ILI9341_DISPON 0x29
#define ILI9341_CASET 0x2A
#define ILI9341_PASET 0x2B
#define ILI9341_RAMWR 0x2C
#define ILI9341_COLMOD 0x3A
#define ILI9341_PORTRAIT_BGR 0x48
#define ILI9341_RGB565 0x55
#define ILI9341_PIXELS_PER_WRITE 64

/// ТЕОРИЯ /// п4.3.2 ///
// COLMOD со значением 0x55 задаёт формат RGB565. 
//  Оставьте пять старших бит красного, шесть старших бит зелёного и пять старших бит синего. 
//  Старший байт отправляется первым. Например, красный цвет 0xFF0000 даёт байты F8 00.
// CASET задаёт диапазон столбцов, 
// PASET — диапазон строк. 
//  Концы обоих диапазонов входят в окно. 
//  Для ширины 2 при X = 2 это столбцы 2 и 3. 
//  Координаты передаются парами байтов в том же порядке.

// Преобразует 32 битное число, записанное в api-parser.h в 16-битный формат rgb565
static uint16_t rgb565(uint32_t color) {
    return (uint16_t)(((color >> 8) & 0xF800u) |
                      ((color >> 5) & 0x07E0u) |
                      ((color >> 3) & 0x001Fu));
}

// Координаты x и y из 16 бит в массив bytes
static void pack_pixel(uint8_t *bytes, uint16_t pixel) {
    bytes[0] = (uint8_t)(pixel >> 8);   // старший байт
    bytes[1] = (uint8_t)pixel;          // младший байт
}

// Установить размеры экрана (области x,y,a,b)
static bool set_range(const ili9341_driver_t *driver, uint8_t command, uint16_t start, uint16_t stop) {
    // printf("driver = %p\n", driver);
    uint8_t bytes[4];
    pack_pixel(bytes, start);
    pack_pixel(bytes + 2, stop);
    // printf("comand = 0x%02X, start = %u, stop = %u, sizeof bytes = %u\n", command, (unsigned)start, (unsigned)stop, (unsigned)sizeof bytes);
    // printf("bytes = 0x%02X, 0x%02X, 0x%02X, 0x%02X\n", bytes[0], bytes[1], bytes[2], bytes[3]);
    bool res = ili9341_write_command(driver, command, bytes, sizeof bytes);
    // printf("ili9341_write_command(driver, command, bytes, sizeof bytes) = %i\n", res);
    return res;
    // return ili9341_write_command(driver, command, bytes, sizeof bytes);
}



// Инициализация Драйвера экрана
void ili9341_init(ili9341_driver_t *driver, display_mif_t *display_mif,
                  spi_pif_t *spi, gpio_pif_t *cs, gpio_pif_t *dc,
                  gpio_pif_t *reset, gpio_pif_t *backlight, time_pif_t *time)
{
    // Функция ili9341_init укладывает ссылки из специальной структуры данных: static middleware_t middleware = {0}; 

    // Настройка шины
    driver->bus.spi = spi;  // Интерфейс платформы
    driver->bus.cs = cs;    // 0 - сигнал экрану "сейчас пойдут данные", 1 - передача закончилась (0 - "Chip select input pin (“Low” enable)")
    driver->bus.dc = dc;    // DCX = ’1’, data is selected.  DCX = ’0’, command is selected

    // Настройка структур
    driver->reset = reset;
    driver->backlight = backlight;
    driver->time = time;

    // Настройка интерфейса дисплея
    display_mif->context = driver;
    display_mif->width   = ILI9341_WIDTH;           // ili9341-driver.h //
    display_mif->height  = ILI9341_HEIGHT;          // ili9341-driver.h //
    display_mif->write   = ili9341_display_write;   // ili9341-driver.h //
    display_mif->fill    = ili9341_display_fill;    // ili9341-driver.h //
}

/// При сбросе драйвер удерживает RESET на низком уровне, 
//  затем поднимает его и ждёт запуска контроллера. 
//  Для переключения подсветки достаточно одного вызова функции платформы.

static void ili9341_reset(const ili9341_driver_t *driver)
{
    driver->reset->set(driver->reset->context, false);
    driver->time->delay_ms(driver->time->context, 20);
    driver->reset->set(driver->reset->context, true);
    driver->time->delay_ms(driver->time->context, 150);
}


/// Запустить дисплей
//  Сделайте аппаратный сброс. После SLPOUT выдержите 120 мс. 
//  Задайте RGB565 и ориентацию 0x48, включите вывод изображения командой DISPON. 
//  После успешного запуска включите подсветку.
bool ili9341_start(const ili9341_driver_t *driver) {
    const uint8_t format      = ILI9341_RGB565      ;   // 0x55 - RBG565
    const uint8_t orientation = ILI9341_PORTRAIT_BGR;   // 0x48 - Горизонтальная ориентация
    ili9341_set_backlight(driver, false);   // отключить подсветку
    ili9341_reset(driver);                  // перезапустить экран через резистр reset
    if (!ili9341_write_command(driver, ILI9341_SLPOUT, NULL, 0)) // 0x11 - SLPOUT — команда выхода из режима пониженного энергопотребления
        return false;
    driver->time->delay_ms(driver->time->context, 120); // Подождать 120 мс

    // Установка ориентации и вывод изображения на экран
    if (!ili9341_write_command(driver, ILI9341_COLMOD, &format, 1) ||       // ILI9341_COLMOD = 0x3A — это код команды Pixel Format Set (установка формата пикселя)
        !ili9341_write_command(driver, ILI9341_MADCTL, &orientation, 1) ||  // ILI9341_MADCTL = 0x36 - команда для записи регистра ориентации
        !ili9341_write_command(driver, ILI9341_DISPON, NULL, 0))            // ILI9341_DISPON = 0x29 — это команда включает вывод изображения на дисплей
        return false;

    ili9341_set_backlight(driver, true);    // включить подсветку
    return true;
}

/// Для диагностики ili9341_read_id читает два байта модели через индекс 0x12 и следующий. 
//  При сбое чтения, 0x0000 или 0xFFFF функция возвращает false, 
//  а команда disp_id отвечает ERR_DISPLAY.

bool ili9341_read_id(const ili9341_driver_t *driver, uint16_t *id) {
    // ILI9341_READ_INDEX     - 0xD9 — адрес регистра Power On/Off (PWR_ON). 
    //  При записи в него 1 контроллер включает дисплей, при 0 — отключает. 
    //  Используется при инициализации и сбросе модуля. 
    // ILI9341_ID_FIRST_INDEX - 0x12 — адрес регистра Display Control (DISP_ON). 
    //  При значении 1 активирует дисплей, при 0 — отключает.
    // ILI9341_RDID4          - 0xD3 — команда RDID4 (Read ID4). 
    //  Считывает 16-битное значение. 
    //  Для оригинального чипа ILI9341 обычно возвращается 0x0093 
    //  (в шестнадцатеричном виде — 0x9341). 
    // Это ключевой маркер: если после включения в этом регистре лежит 0x9341, 
    //  значит, контроллер — ILI9341. 

    // printf("driver = %p\n", driver);

    // Тут какая-то хрень с записью команды активации устройства (включение и активация дисплея)
    // А затем чтения 16бит в переменную reply
    uint8_t reply[2];
    for (size_t i = 0; i < sizeof reply; ++i)
    {
        uint8_t index = (uint8_t)(ILI9341_ID_FIRST_INDEX + i);
        if (!ili9341_write_command(driver, ILI9341_READ_INDEX, &index, 1) ||
            !ili9341_read_command(driver, ILI9341_RDID4, &reply[i], 1))
            return false;
    }

    // Ниже набор команд по получению id устройства
    uint16_t value = (uint16_t)((uint16_t)reply[0] << 8) | reply[1];
    if (value == 0 || value == UINT16_MAX)
        return false;

    *id = value;
    return true;
}

// Включение подсветки экрана
void ili9341_set_backlight(const ili9341_driver_t *driver, bool enabled) {
    driver->backlight->set(driver->backlight->context, enabled);
}

// Команда записи в значений по шине в экран
bool ili9341_write_command(const ili9341_driver_t *driver, uint8_t command, const uint8_t *data, size_t size) {
    return ili9341_bus_write_command(&driver->bus, command, data, size);
}

// Команда чтения по шине с экрана
bool ili9341_read_command(const ili9341_driver_t *driver, uint8_t command, uint8_t *buffer, size_t length) {
    return ili9341_bus_read_command(&driver->bus, command, buffer, length);
}


/// Реализуйте ili9341_bus_test. 
//  Сначала прочитайте исходное значение регистра. 
//  Для каждого из двух шаблонов запишите байт и сравните его с ответом на 0x0B. 
//  После успешного исходного чтения попытайтесь вернуть сохранённое значение 
//  даже при ошибке шаблона. 
//  Проверьте восстановление чтением. 
//  Возвращайте успех, когда совпали оба шаблона и восстановлен исходный байт.

/// При успешной проверке команда disp_test_bus отвечает OK MADCTL 0x48 0xA8 RESTORED.

bool ili9341_bus_test(const ili9341_driver_t *driver) {
    // ILI9341_RDDMADCTL - 0x0B - команда для чтения регистра ориентации
    // ILI9341_MADCTL    - 0x36 - команда для записи регистра ориентации

    // printf("driver = %p\n", driver);

    // Три буленовские переменные для проверки корректности теста
    bool test_success_1 = false;
    bool test_success_2 = false;
    bool test_success_final = false;

    // Сначала прочитайте исходное значение регистра. 0x0B
    uint8_t init_val;   // Исходное значение настройки регистра ориентации
    bool init_read_success = ili9341_read_command(driver, ILI9341_RDDMADCTL, &init_val, 1);
    if (init_read_success)
    {

        // Для каждого из двух шаблонов запишите байт и сравните его с ответом на 0x0B.
        uint8_t madctl_1 = 0x48; // ориентация дисплея Портретная (вертикальная)	240 × 320	MX = 1 (отражение по горизонтали)
        uint8_t madctl_2 = 0xA8; // ориентация дисплея Альбомная (горизонтальная)	320 × 240	MV = 1 (поменяны строки и столбцы)

        // Сделали ориентацию вертикальной
        bool write_success_1 = ili9341_write_command(driver, ILI9341_MADCTL, &madctl_1, 1);
        if (write_success_1)
        {
            uint8_t read_val_1;
            bool read_success_1 = ili9341_read_command(driver, ILI9341_RDDMADCTL, &read_val_1, 1);
            if (read_success_1 && read_val_1 == madctl_1)
                test_success_1 = true;
        }

        // // Сделали ориентацию горизонтальной
        bool write_success_2 = ili9341_write_command(driver, ILI9341_MADCTL, &madctl_2, 1);
        if (write_success_2)
        {
            uint8_t read_val_2;
            bool read_success_2 = ili9341_read_command(driver, ILI9341_RDDMADCTL, &read_val_2, 1);
            if (read_success_2 && read_val_2 == madctl_2)
                test_success_2 = true;
        }

        // После успешного исходного чтения попытайтесь вернуть сохранённое значение даже при ошибке шаблона.
        bool write_success_final = ili9341_write_command(driver, ILI9341_MADCTL, &init_val, 1);
        if (write_success_final)
        {
            // Проверьте восстановление чтением.
            uint8_t read_val_final;
            bool read_success_final = ili9341_read_command(driver, ILI9341_RDDMADCTL, &read_val_final, 1);
            if (read_success_final && read_val_final == init_val)
                test_success_final = true;
        }
    }

    // Возвращайте успех, когда совпали оба шаблона и восстановлен исходный байт.
    return test_success_1 && test_success_2 && test_success_final;
}

/// ТЕОРИЯ /// п4.3.2 ///
// Проверьте границы и задайте столбцы и строки. 
//  После RAMWR отправьте пиксели порциями до 64, удерживая CS активным. 
//  Каждый цвет преобразуется в RGB565. 
//  При короткой записи функция возвращает false и освобождает шину.

//  В конец libs/ili9341/src/ili9341-driver.c добавьте код записи и заливки окна. 
//  Разберите, как write_area готовит порцию из массива цветов для write 
//  и переиспользует одноцветную порцию для fill.
static bool write_area(const ili9341_driver_t *driver,
                       uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       const uint32_t *pixels, uint32_t color)
{
    // printf("driver = %p\n", driver);
    // printf("x,y,w,h= %u,%u,%u,%u\n", (unsigned)x, (unsigned)y, (unsigned)width, (unsigned)height);
    // Проверка допустимых диапазонов области (окна)
    if (width == 0 || height == 0 ||
        (uint32_t)x + width > ILI9341_WIDTH ||
        (uint32_t)y + height > ILI9341_HEIGHT)
        return false;
    // printf("x + width = %u, ILI9341_WIDTH = %u, y + height = %u, ILI9341_HEIGHT = %u\n", (unsigned)(uint32_t)x + width, ILI9341_WIDTH, (unsigned)(uint32_t)y + height, ILI9341_HEIGHT);

    // Ссылка на шину
    const ili9341_bus_t *bus = &driver->bus;
    // printf("set_range(driver, ILI9341_CASET, x, x + width - 1) = %i\n" , (int)set_range(driver, ILI9341_CASET, x, x + width - 1));
    // printf("set_range(driver, ILI9341_PASET, y, y + height - 1) = %i\n", (int)set_range(driver, ILI9341_PASET, y, y + height - 1));
    // printf("ili9341_bus_begin_write(bus, ILI9341_RAMWR) = %i\n" , (int)ili9341_bus_begin_write(bus, ILI9341_RAMWR));
    // Установка размеров экрана
    if (!set_range(driver, ILI9341_CASET, x, x + width - 1) ||
        !set_range(driver, ILI9341_PASET, y, y + height - 1) ||
        !ili9341_bus_begin_write(bus, ILI9341_RAMWR)) // 0x2C
        return false;

    // printf("ILI9341_CASET = 0x%02X, ILI9341_PASET = 0x%02X, ILI9341_RAMWR = 0x%02X\n", ILI9341_CASET, ILI9341_PASET, ILI9341_RAMWR);


    // Заливка одного цвета в блок на 64 пазиции (ILI9341_PIXELS_PER_WRITE)
    uint8_t bytes[2 * ILI9341_PIXELS_PER_WRITE]; //128 байт
    uint32_t remaining = (uint32_t)width * height;
    uint16_t fill = rgb565(color);
    // Если не понад массив цветов (width x height)
    if (pixels == NULL)
        for (size_t i = 0; i < ILI9341_PIXELS_PER_WRITE; ++i)
            pack_pixel(bytes + 2 * i, fill);

    // Заливка блоком по 64 пикселя из
    bool ok = true;
    while (ok && remaining != 0) {
        size_t count = remaining < ILI9341_PIXELS_PER_WRITE ? remaining : ILI9341_PIXELS_PER_WRITE;
        // Массив цветов подан
        if (pixels != NULL)
            for (size_t i = 0; i < count; ++i)
                pack_pixel(bytes + 2 * i, rgb565(*pixels++));
        
        // Передача блоком по 64 пикселя
        ok = ili9341_bus_write_data(bus, bytes, 2 * count);
        // Уменьшение оставшихся незалитых пикселей
        remaining -= count;
    }

    // CS UP
    ili9341_bus_end(bus);
    return ok;
}

// Завливка дисплея данными из pixels
bool ili9341_display_write(void *context, uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint32_t *pixels) {
    // printf("context = %p\n", context);
    return pixels != NULL && write_area(context, x, y, width, height, pixels, 0);
}

// Заливка дисплея одним цветом
bool ili9341_display_fill(void *context, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color) {
    // printf("context = %p\n", context);
    return write_area(context, x, y, width, height, NULL, color);
}


