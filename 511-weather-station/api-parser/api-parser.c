#include "api-parser/api-parser.h"

#include <string.h>

// Возвращает uint16_t значение координаты в value
static bool coordinate(const char *text, uint16_t *value) {
    size_t length = strlen(text);
    if (length == 0 || length > 5)
        return false;
    uint32_t number = 0;
    for (size_t i = 0; i < length; ++i)
    {
        if (text[i] < '0' || text[i] > '9')
            return false;
        number = number * 10u + (uint32_t)(text[i] - '0');
    }
    if (number > UINT16_MAX)
        return false;
    *value = (uint16_t)number;
    return true;
}

// Возвращает uint32_t значение цвета в value
static bool color(const char *text, display_mif_color_t *value) {
    while (*text == ' ')
        ++text;
    size_t length = strlen(text);
    while (length > 0 && text[length - 1] == ' ')
        --length;
    if (length != 8 || text[0] != '0' || text[1] != 'x')
        return false;

    uint32_t rgb = 0;
    for (size_t i = 2; i < 8; ++i)
    {
        unsigned char c = (unsigned char)text[i];
        if (c >= '0' && c <= '9')
            c -= '0';
        else if (c >= 'A' && c <= 'F')
            c = (unsigned char)(10 + c - 'A');
        else if (c >= 'a' && c <= 'f')
            c = (unsigned char)(10 + c - 'a');
        else
            return false;
        rgb = (rgb << 4) | c;
    }
    *value = rgb;
    return true;
}

// Переводит координаты x, y из текста в числа формата uint16_t
static bool point(const char *x_arg, const char *y_arg, uint16_t *x, uint16_t *y) {
    return coordinate(x_arg, x) && coordinate(y_arg, y);
}

// Возвращает bool значение из принятой команды для включения подсветки экрана
bool api_parse_backlight(const command_t *command, bool *enabled) {
    // должен быть один аргумент, иначе ошибка
    if (command->argc != 1) return false;
    // Должна быть переменная, куда возвращать аргумент
    if (enabled == NULL) return false;

    // Аргумент может принимать значения "0" или "1"
    const char *arg = command->argv[0];
    if (strcmp(arg, "0") != 0 && strcmp(arg, "1") != 0) return false;

    // возврат значения аргумента
    *enabled = arg[0] == '1'; 
    // возврат успеха функции
    return true;    
}

// Возвращает rgb значения для заливки экрана
bool api_parse_screen(const command_t *command, display_mif_color_t *rgb) {
    // Один аргумент цвета формата 0xFFFFFF
    return command->argc == 1 && color(command->argv[0], rgb);
}

// Возвращает координаты точки и её цвет
bool api_parse_pixel(const command_t *command, uint16_t *x, uint16_t *y, display_mif_color_t *rgb) {
    // Три аргумента x,y длиной до 5 символов и цвет формата 0xFFFFFF
    return command->argc == 3 && 
           point(command->argv[0], command->argv[1], x, y) &&
           color(command->argv[2], rgb);
}

// // Возвращает координаты прямоугольника и его цвет (для заливки) // п4.3.3 //
// bool api_parse_shape(const command_t *command, uint16_t *x, uint16_t *y, uint16_t *a, uint16_t *b, display_mif_color_t *rgb) {
//     // Четыре аргумента x,y,a,b длиной до 5 символов и цвет (tail) формата 0xFFFFFF
//     return command->argc == 4 && command->tail != NULL &&
//            point(command->argv[0], command->argv[1], x, y) &&
//            point(command->argv[2], command->argv[3], a, b) && 
//            color(command->tail, rgb);
// }

// Возвращает координаты прямоугольника и его цвет (для заливки)  // п4.3.4 //
bool api_parse_shape(const command_t *command, uint16_t *x, uint16_t *y, uint16_t *a, uint16_t *b, display_mif_color_t *rgb) {
    // Пять аргумента x,y,a,b длиной до 5 символов и цвет формата 0xFFFFFF
    return command->argc == 5 &&
           point(command->argv[0], command->argv[1], x, y) &&
           point(command->argv[2], command->argv[3], a, b) && 
           color(command->argv[4], rgb);
}

// Возвращает координаты начала текста и его цвет и заливку, а так же сам "текст"
bool api_parse_text(const command_t *command, uint16_t *x, uint16_t *y, display_mif_color_t *fg, display_mif_color_t *bg, const char **text) {
    // Обязательны 5 аргументов. x,y длиной до 5 символов; цвет текста fg и фона bg в формате 0xFFFFFF; текст (не пустой)
    if (command->argc != 5 || 
        command->argv[4][0] == '\0' ||
        !point(command->argv[0], command->argv[1], x, y) ||
        !color(command->argv[2], fg) || 
        !color(command->argv[3], bg))
        return false;

    // Ссылка на переменную обязательна
    if (text == NULL) return false;

    // Сохраняем ссылку на принятый текст
    *text = command->argv[4];
    return true;
}

