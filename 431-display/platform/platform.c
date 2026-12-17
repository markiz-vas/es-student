// заголовочный файл Модуль работы с железом (gpio_, stdio_)
#include "platform.h"
// заголовочные файлы для stdio_init_all
// ради типов SDK, [getchar_timeout_us], [PICO_ERROR_TIMEOUT], NULL, uint
#include "pico/stdlib.h"
// заголовочные файлы для gpio_init
// заголовочные файлы для gpio_set_dir, gpio_put 
#include "hardware/gpio.h"
// заголовочные файлы интерфейса spi
#include "hardware/spi.h"


/// LED /// BEGIN ///
// Pico W devices use a GPIO on the WIFI chip for the LED,
// so when building for Pico W, CYW43_WL_GPIO_LED_PIN will be defined // pico_w //
#if defined(CYW43_WL_GPIO_LED_PIN)
#include "pico/cyw43_arch.h"
#endif
// Вывод светодиода GPI0
#define LED_PIN 0

// Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
static void f_led_init(void) {
    // Perform initialisation
    // For Pico W devices we need to initialise the driver etc // pico_w //
    #if defined(CYW43_WL_GPIO_LED_PIN)  
    int rc = cyw43_arch_init();         
    hard_assert(rc == PICO_OK);         
    #endif                              

    // Initialisation GPIO
    gpio_init(LED_PIN);                 // инициализируем пин светодиода
    gpio_set_dir(LED_PIN, GPIO_OUT);    // настраиваем пин светодиода на выход
}

// включить светодиод
void platform_led_set(bool on) {
    gpio_put(LED_PIN, on);
    
    // pico_w //   
    #if defined(CYW43_WL_GPIO_LED_PIN)
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
    #endif
}

/// LED /// END ///


// выводы для дисплея ILI9341
#define PLATFORM_MISO_PIN 16
#define PLATFORM_CS_PIN 17
#define PLATFORM_SCK_PIN 18
#define PLATFORM_MOSI_PIN 19
#define PLATFORM_DC_PIN 20
#define PLATFORM_RESET_PIN 21
#define PLATFORM_BACKLIGHT_PIN 22
// частота 10МГц
#define PLATFORM_SPI_HZ 10000000

// Состояния выводов PLATFORM_GPIO
typedef enum {
    PLATFORM_GPIO_PULL_DISABLE = 0,
    PLATFORM_GPIO_PULL_UP = 1,
    PLATFORM_GPIO_PULL_DOWN = 2,
} platform_gpio_pull_t;


typedef struct {
    uint pin;
    int dir;
    bool init_level;
    platform_gpio_pull_t pull;
} platform_gpio_t;

typedef struct {
    platform_gpio_t cs;
    platform_gpio_t dc;
    platform_gpio_t reset;
    platform_gpio_t backlight;
} platform_t;

static pif_t pif = {0};
static platform_t platform = {0};

static void platform_gpio_set(void *context, bool high);
static bool platform_gpio_get(void *context);

static bool platform_init_gpio(gpio_pif_t *gpio_pif, platform_gpio_t *gpio,
                               uint pin, int dir, bool init_level,
                               platform_gpio_pull_t pull)
{
    if (pin >= NUM_BANK0_GPIOS)
        return false;

    *gpio = (platform_gpio_t){
        .pin = pin,
        .dir = dir,
        .init_level = init_level,
        .pull = pull,
    };

    gpio_init(pin);
    gpio_set_pulls(pin, pull == PLATFORM_GPIO_PULL_UP, pull == PLATFORM_GPIO_PULL_DOWN);
    if (dir == GPIO_OUT)
        gpio_put(pin, init_level);
    gpio_set_dir(pin, dir);

    gpio_pif->context = gpio;
    gpio_pif->get = platform_gpio_get;
    gpio_pif->set = platform_gpio_set;

    return true;
}

static void platform_gpio_set(void *context, bool high) {
    if (context == NULL)
        return;

    const platform_gpio_t *gpio = context;
    gpio_put(gpio->pin, high);
}

static bool platform_gpio_get(void *context) {
    if (context == NULL)
        return false;

    const platform_gpio_t *gpio = context;
    return gpio_get(gpio->pin);
}

static void platform_delay_ms(void *context, uint32_t ms) {
    (void)context;
    sleep_ms(ms);
}

static uint64_t platform_now_ms(void *context) {
    (void)context;
    return time_us_64() / 1000u;
}

static size_t platform_spi_read(void *context, uint8_t *buffer, size_t length) {
    return (size_t)spi_read_blocking(context, 0, buffer, length);
}

static size_t platform_spi_write(void *context, const uint8_t *data, size_t size) {
    return (size_t)spi_write_blocking(context, data, size);
}



// запускает стандартный ввод-вывод и настраивает выводы
// заполняет данные протокола pif
pif_t *platform_init(void) {
    spi_init(spi0, PLATFORM_SPI_HZ);
    gpio_set_function(PLATFORM_MISO_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PLATFORM_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PLATFORM_MOSI_PIN, GPIO_FUNC_SPI);
    gpio_pull_down(PLATFORM_MISO_PIN);

    pif.spi.context = spi0;
    pif.spi.read = platform_spi_read;
    pif.spi.write = platform_spi_write;

    platform_init_gpio(&pif.cs, &platform.cs, PLATFORM_CS_PIN, GPIO_OUT, true, PLATFORM_GPIO_PULL_DISABLE);
    platform_init_gpio(&pif.dc, &platform.dc, PLATFORM_DC_PIN, GPIO_OUT, false, PLATFORM_GPIO_PULL_DISABLE);
    platform_init_gpio(&pif.reset, &platform.reset, PLATFORM_RESET_PIN, GPIO_OUT, true, PLATFORM_GPIO_PULL_DISABLE);
    platform_init_gpio(&pif.backlight, &platform.backlight, PLATFORM_BACKLIGHT_PIN, GPIO_OUT, false, PLATFORM_GPIO_PULL_DISABLE);

    pif.time.delay_ms = platform_delay_ms;
    pif.time.now_ms = platform_now_ms;

    // обязательно для работы com-порта
    stdio_init_all();

    // Инициализация, настраивает вывод на выход и гасит/зажигает светодиод
    f_led_init();

    return &pif;

    /// ТЕОРИЯ /// п4.3.1 ///
    // НИХРЕНА В НЕЙ НЕТ. Догадываемся сами, что делают все эти функции, и как связаны драйвера, уровни и прочее. 
    // Ранее в теории этого почти не было. Тупо передираем код, не понимая, как он устроен. 
}
