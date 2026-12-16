# Минимальная версия CMake
cmake_minimum_required(VERSION 3.15)

# Строка project — типовая, она задаёт имя проекта.
project(api)

# PROJECT_NAME (англ. project name) — переменная CMake,
# в которую попадает имя, объявленное командой project().
# Запись ${PROJECT_NAME} подставляет имя проекта в любом месте
# описания сборки, это позволяет задавать имя в файле ровно один раз.

# Из чего собирать.
# Типовая команда: создать цель сборки с именем ${PROJECT_NAME}
# из перечисленных исходных файлов. (*.c)
# add_library устроена так же, как add_executable, но описывает библиотеку; 
# слово STATIC означает, что её код при сборке войдёт в образ прошивки. 
# В описании прошивки от модуля остаётся только имя:
add_library(${PROJECT_NAME} STATIC
    src/api.c
)

# Указываем где искать заголовочные файлы (*.h)
# Слово PRIVATE означает, что путь нужен только при сборке этой цели и никуда дальше не передаётся.
# PUBLIC — что она нужна и её пользователям, и те получают её вместе с библиотекой.
target_include_directories(${PROJECT_NAME} PUBLIC
   include
)

# С какими библиотеками. Тоже типовая: указать, на что опирается ваш код.
target_link_libraries(${PROJECT_NAME} PUBLIC
    stdio_text_protocol             # текстовый протокол
)


# п4.3.1
# add_library(api STATIC src/api.c)
# target_include_directories(api PUBLIC include)
# target_link_libraries(api PUBLIC stdio_text_protocol)
# ## ТЕОРИЯ п4.1.1 ## stdio_text_protocol подключаем как PUBLIC, потому что заголовок api.h использует тип command_t
