# Минимальная версия CMake
cmake_minimum_required(VERSION 3.15)

# Плата и микроконтроллер.
# Специфика Pico: по этим двум значениям SDK выберет нужные библиотеки
# и загрузчик под микросхему памяти, распаянную на плате
set(PICO_BOARD pico)
set(PICO_PLATFORM rp2040)

# Подключение SDK. Сначала подключается сценарий поиска,
# затем объявляется проект, затем вызывается инициализация —
# после неё становятся доступны библиотеки и команды производителя.
include(pico_sdk_import.cmake)

# Строка project — типовая, она задаёт имя проекта.
project(421_bme C CXX ASM)

# PROJECT_NAME (англ. project name) — переменная CMake,
# в которую попадает имя, объявленное командой project().
# Запись ${PROJECT_NAME} подставляет имя проекта в любом месте
# описания сборки, это позволяет задавать имя в файле ровно один раз.

# Порядок важен: pico_sdk_init() вызывается после объявления проекта.
pico_sdk_init()

# Команда для компилятора
# Ключ -Wall включает предупреждения о коде, который скорее всего написан с ошибкой. 
# add_compile_options() отдаёт ключ всем целям проекта. # В задании п2.3.6 появятся библиотеки, и он достанется и им.
add_compile_options(-Wall)

# Команда создаёт макрос: #define PICO_STDIO_USB_STDOUT_TIMEOUT_US 10000
add_compile_definitions(PICO_STDIO_USB_STDOUT_TIMEOUT_US=10000)
## ТЕОРИЯ п4.2.1 ## 
#   PICO_STDIO_USB_STDOUT_TIMEOUT_US ограничивает ожидание места в буфере вывода USB десятью миллисекундами. 
#   Если терминал не читает строки, вывод не задержит суперцикл надолго.

# libs лежит вне папки проекта: второй аргумент задаёт каталог сборки
add_subdirectory(../libs ${CMAKE_BINARY_DIR}/libs)      # подключение папок библиотеки (../libs/CMakeLists.txt)
# add_subdirectory(../libs/bme280-driver bme280-driver)   # подключение библиотеки драйвера датчика BME280 (можно удалять)



### PLATFORM ### START ###
# Из чего собирать.
# Типовая команда: создать цель сборки с именем ${PROJECT_NAME}
# из перечисленных исходных файлов. (*.c)
# add_library устроена так же, как add_executable, но описывает библиотеку; 
# слово STATIC означает, что её код при сборке войдёт в образ прошивки. 
# В описании прошивки от модуля остаётся только имя:
add_library(platform STATIC
    platform/platform.c    # железо прибора: единственное место проекта с SDK
)

# путь к заголовкам
target_include_directories(platform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# путь к заголовкам — папка проекта, platform подключает pico_stdlib как PRIVATE;
target_link_libraries(platform PRIVATE
    pico_stdlib             # основная библиотека SDK
    hardware_i2c            # подключение библиотеки протокола i2c
    # hardware_spi          # подключение библиотеки протокола spi
    # pico_multicore        # подключение второго ядра (мультизадачность)
    # pico_i2c_slave        # подключение протокола i2c на ведомом устройстве
    # pico_cyw43_arch_none  # pico_w #  # we need Wifi to access the GPIO, but we don't need anything else
)
### PLATFORM ### END ###


### LOGIC ### START ###
# логика прибора: задачи и команды, без SDK
add_library(logic STATIC
    # исходники api, led-task, button-task и pi-task
    logic/api/api.c                     # протокол usb-COM_port
    logic/api/api-callbacks.c           # команды и вызов обработчиков (printf)
)

# путь к заголовкам — папка logic
# через этот путь logic находит и firmware.h
target_include_directories(logic PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    logic                  # папка с библиотекой logic
)

# stdio_text_protocol — PUBLIC, остальные библиотеки — PRIVATE
# Подключаем внешние библиотеки
target_link_libraries(logic 
    PUBLIC  stdio-text-protocol     # подключение библиотеки протокола (она нужна пользователям библиотеки, и те получают её вместе с библиотекой)
    PRIVATE platform                # подключение к пинам платы
    PRIVATE bme280_driver           # подключение библиотеки драйвера датчика BME280
)
## ТЕОРИЯ п4.1.1 ## stdio_text_protocol подключаем как PUBLIC, потому что заголовок api.h использует тип command_t
### LOGIC ### END ###



# Из чего собирать.
# Типовая команда: создать цель сборки с именем ${PROJECT_NAME}
# из перечисленных исходных файлов. (*.c)
add_executable(${PROJECT_NAME}
   ${CMAKE_CURRENT_SOURCE_DIR}/main.c
)

# С какими библиотеками. Тоже типовая: указать, на что опирается ваш код.
# pico_stdlib — основная библиотека SDK, из неё берутся gpio_init, gpio_put, sleep_ms.
target_link_libraries(${PROJECT_NAME}
    # Библиотеки SDK
    pico_stdlib             # основная библиотека SDK  # если её отключить, то ошибка линковки

    # Внешние библиотеки
    # bme280_driver         # подключение библиотеки драйвера датчика BME280
     
    # Внутринние библиотеки проекта
    logic                   # логика всех задач
    platform                # подключение к пинам платы
)

# направить стандартный ввод-вывод в USB, создаем виртуальный COM-port
pico_enable_stdio_usb(${PROJECT_NAME} 1)
# UART как канал не используем, он ведёт на два вывода корпуса, и без переходника читать с них нечего
pico_enable_stdio_uart(${PROJECT_NAME} 0)

# В каких форматах выдать результат.
# Специфика Pico: кроме основного образа получить файлы .bin и .uf2 —
# последний понадобится для записи прошивки в плату.
pico_add_extra_outputs(${PROJECT_NAME})

