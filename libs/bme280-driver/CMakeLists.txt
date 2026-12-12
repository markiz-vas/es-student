# Минимальная версия CMake
cmake_minimum_required(VERSION 3.15)

# # Строка project — типовая, она задаёт имя проекта.
# project(bme280_driver)
# # bme280-driver # подключение библиотеки драйвера датчика BME280

# # PROJECT_NAME (англ. project name) — переменная CMake,
# # в которую попадает имя, объявленное командой project().
# # Запись ${PROJECT_NAME} подставляет имя проекта в любом месте
# # описания сборки, это позволяет задавать имя в файле ровно один раз.

# # Из чего собирать.
# # Типовая команда: создать цель сборки с именем ${PROJECT_NAME}
# # из перечисленных исходных файлов. (*.c)
# # add_library устроена так же, как add_executable, но описывает библиотеку; 
# # слово STATIC означает, что её код при сборке войдёт в образ прошивки. 
# # В описании прошивки от модуля остаётся только имя:
# add_library(${PROJECT_NAME} STATIC
#     src/bme280-driver.c
# )

# # Указываем где искать заголовочные файлы (*.h)
# # Слово PRIVATE означает, что путь нужен только при сборке этой цели и никуда дальше не передаётся.
# # PUBLIC — что она нужна и её пользователям, и те получают её вместе с библиотекой.
# target_include_directories(${PROJECT_NAME} PUBLIC
#     # ${CMAKE_CURRENT_SOURCE_DIR}
#     include
# )

# В задании тупая версия библиотеки, отличается от того, чему нас учили в задании п2.3.6
add_library(bme280_driver STATIC bme280-driver.c)
target_include_directories(bme280_driver PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})