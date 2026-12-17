#include "api-parser/api-parser.h"

#include <string.h>

// Возвращает u_int32 значение цвета в value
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

// // Возвращает координаты точки и её цвет
// bool api_parse_pixel(const command_t *command, uint16_t *x, uint16_t *y, display_mif_color_t *rgb) {
//     return false;
// }

// // Возвращает координаты прямоугольника и его цвет (для заливки)
// bool api_parse_shape(const command_t *command, uint16_t *x, uint16_t *y, uint16_t *a, uint16_t *b, display_mif_color_t *rgb) {
//     return false;
// }

// // Возвращает координаты начала текста и его цвет и заливку, а так же сам "текст"
// bool api_parse_text(const command_t *command, uint16_t *x, uint16_t *y, display_mif_color_t *fg, display_mif_color_t *bg, const char **text) {
//     return false;
// }

