# Минимальная версия CMake
cmake_minimum_required(VERSION 3.15)

# Плата и микроконтроллер.
# Специфика Pico: по этим двум значениям SDK выберет нужные библиотеки
# и загрузчик под микросхему памяти, распаянную на плате
set(PICO_BOARD pico)
# set(PICO_PLATFORM rp2040)   # п4.3.1

# Подключение SDK. Сначала подключается сценарий поиска,
# затем объявляется проект, затем вызывается инициализация —
# после неё становятся доступны библиотеки и команды производителя.
include(pico_sdk_import.cmake)

# Строка project — типовая, она задаёт имя проекта.
project(511_weather_station C CXX ASM)

# PROJECT_NAME (англ. project name) — переменная CMake,
# в которую попадает имя, объявленное командой project().
# Запись ${PROJECT_NAME} подставляет имя проекта в любом месте
# описания сборки, это позволяет задавать имя в файле ровно один раз.

# Порядок важен: pico_sdk_init() вызывается после объявления проекта.
pico_sdk_init()

# Команда для компилятора cmake
# CMAKE_EXPORT_COMPILE_COMMANDS — это переключатель, который говорит CMake: 
#   «Сгенерируй для проекта compile_commands.json с полным списком команд компиляции». 
#   Без него многие современные инструменты разработки не смогут корректно работать с кодом на C/C++.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


# Команда для компилятора
# Ключ -Wall включает предупреждения о коде, который скорее всего написан с ошибкой. 
# -Wall — включает самые распространённые предупреждения о подозрительных конструкциях кода
# -Wextra — включает дополнительные предупреждения, которых нет в -Wall
# add_compile_options() отдаёт ключ всем целям проекта. # В задании п2.3.6 появятся библиотеки, и он достанется и им.
add_compile_options(-Wall -Wextra)

# Команда создаёт макрос: #define PICO_STDIO_USB_STDOUT_TIMEOUT_US 10000
add_compile_definitions(PICO_STDIO_USB_STDOUT_TIMEOUT_US=10000)
## ТЕОРИЯ п4.2.1 ## 
#   PICO_STDIO_USB_STDOUT_TIMEOUT_US ограничивает ожидание места в буфере вывода USB десятью миллисекундами. 
#   Если терминал не читает строки, вывод не задержит суперцикл надолго.

# libs лежит вне папки проекта: второй аргумент задаёт каталог сборки
add_subdirectory(../libs ${CMAKE_BINARY_DIR}/libs)      # подключение папок библиотеки (../libs/CMakeLists.txt)
# Подключение каждой библиотеке по отдельности
# add_subdirectory(../libs/bme280-driver bme280-driver)             # библиотека драйвера датчика BME280
# add_subdirectory(../libs/interfaces interfaces)                     # библиотека интерфеса mif и pif
# add_subdirectory(../libs/stdio-text-protocol stdio-text-protocol)   # библиотека текстового протокола по usb
# add_subdirectory(../libs/api api)                                   # библиотека работы с командами (связь текста и обработчика)
# add_subdirectory(../libs/ili9341 ili9341)                           # библиотека драйвера экрана ILI9341
# add_subdirectory(../libs/display display)                           # библиотека функций работы с дисплеем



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
# target_include_directories(platform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}") # п4.3.1
target_include_directories(platform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# путь к заголовкам — папка проекта, platform подключает pico_stdlib как PRIVATE;
# target_link_libraries(platform PUBLIC pif pico_stdlib PRIVATE hardware_spi) # п4.3.1
target_link_libraries(platform PUBLIC
    pif                     # platform interfaces
    pico_stdlib             # основная библиотека SDK
)
target_link_libraries(platform PRIVATE
    # pico_stdlib           # основная библиотека SDK   # раньше эта библиотека была в PRIVATE
    hardware_spi            # подключение библиотеки протокола spi
    hardware_i2c            # подключение библиотеки протокола i2c
    # pico_multicore        # подключение второго ядра (мультизадачность)
    # pico_i2c_slave        # подключение протокола i2c на ведомом устройстве
    # pico_cyw43_arch_none  # pico_w #  # we need Wifi to access the GPIO, but we don't need anything else
)
### PLATFORM ### END ###


### MIDDLEWARE ### START ###
# протокольный уровень прибора, новое с п4.3.1
add_library(middleware STATIC 
    middleware/middleware.c             # протокольный уровень (mif)
) # п4.3.1

# путь к заголовкам
# target_include_directories(middleware PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}") # п4.3.1
target_include_directories(middleware PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# stdio_text_protocol — PUBLIC, остальные библиотеки — PRIVATE
# Подключаем внешние библиотеки
target_link_libraries(middleware PUBLIC 
    ili9341             # подключение библиотеки драйвера датчика ILI9341
    display             # подключение библиотека функций работы с дисплеем
    # bme280_driver     # подключение библиотеки драйвера датчика BME280
    bme280_driver_pif   # подключение библиотеки драйвера датчика BME280 с шиной и i2c интерфейсом

) # п4.3.1
### MIDDLEWARE ### END ###


# ### LOGIC ### START ###   Исчезает в проекте п4.3.1
# # логика прибора: задачи и команды, без SDK
# add_library(logic STATIC
#     # исходники api, led-task, button-task и pi-task
#     logic/api/api.c                     # протокол usb-COM_port
#     logic/api/api-callbacks.c           # команды и вызов обработчиков (printf)
# )

# # путь к заголовкам — папка logic
# # через этот путь logic находит и firmware.h
# target_include_directories(logic PUBLIC
#     ${CMAKE_CURRENT_SOURCE_DIR}
#     logic                  # папка с библиотекой logic
# )

# # stdio_text_protocol — PUBLIC, остальные библиотеки — PRIVATE
# # Подключаем внешние библиотеки
# target_link_libraries(logic 
#     PUBLIC  stdio-text-protocol     # подключение библиотеки протокола (она нужна пользователям библиотеки, и те получают её вместе с библиотекой)
#     PRIVATE platform                # подключение к пинам платы
#     PRIVATE bme280_driver           # подключение библиотеки драйвера датчика BME280
# )
# ## ТЕОРИЯ п4.1.1 ## stdio_text_protocol подключаем как PUBLIC, потому что заголовок api.h использует тип command_t
# ### LOGIC ### END ###



# Из чего собирать.
# Типовая команда: создать цель сборки с именем ${PROJECT_NAME}
# из перечисленных исходных файлов. (*.c)
# add_executable(${PROJECT_NAME} main.c api-callbacks.c api-parser/api-parser.c) # п4.3.1
add_executable(${PROJECT_NAME}
    # ${CMAKE_CURRENT_SOURCE_DIR}/main.c  
    main.c                              # стартовый файл приложения
    api-callbacks.c                     # команды и вызов обработчиков (printf)
    api-parser/api-parser.c             # не знаю зачем это, но скорее всего для обработки текстовых команд
    ui/ui.c                             # проверка работы протоколов, тестовый запуск основных задач прибора
    clock/clock.c                       # модуль приема (установки) и вывода времени на приборе
    weather/weather.c                   # модуль работы с датчиком BME280 и передачи информации на экран
)

# С какими библиотеками. Тоже типовая: указать, на что опирается ваш код.
# pico_stdlib — основная библиотека SDK, из неё берутся gpio_init, gpio_put, sleep_ms.
# target_link_libraries(${PROJECT_NAME} PRIVATE api middleware platform) # п4.3.1
target_link_libraries(${PROJECT_NAME} PRIVATE
    # Библиотеки SDK        # п4.3.1 - была перенесена в библиотеку platform
    # pico_stdlib           # основная библиотека SDK  # если её отключить, то ошибка линковки

    # Внешние библиотеки
    # bme280_driver         # подключение библиотеки драйвера датчика BME280
     
    # Внутринние библиотеки проекта
    # logic                 # логика всех задач
    api                     # библиотека работы с текстовым протоколом (раньше была частью logic)
    middleware              # протокольный уровень (mif)
    platform                # подключение к пинам платы
    display                 # подключение библиотека функций работы с дисплеем
)

# направить стандартный ввод-вывод в USB, создаем виртуальный COM-port
pico_enable_stdio_usb(${PROJECT_NAME} 1)
# UART как канал не используем, он ведёт на два вывода корпуса, и без переходника читать с них нечего
pico_enable_stdio_uart(${PROJECT_NAME} 0)

# В каких форматах выдать результат.
# Специфика Pico: кроме основного образа получить файлы .bin и .uf2 —
# последний понадобится для записи прошивки в плату.
pico_add_extra_outputs(${PROJECT_NAME})

