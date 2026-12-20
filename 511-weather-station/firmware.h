//firmware.h // заголовочный файл паспорта прошивки
#pragma once

// Название модуля и его версия
#define FIRMWARE_NAME "es-station"
#define FIRMWARE_VERSION "5.1.1"

// Информация о проекте
#define FIRMWARE_PROJECT "511-weather-station"
#define FIRMWARE_REPO "https://github.com/markiz-vas/es-student"
#define TASK_INFO "п5.1.1 Портативная метеостанция"

// тип со сведениями о проекте: Имя, сайт, задание, время и др.
typedef struct
{
    char *firmware_name     ; // Имя проекта      // "es-cmd-usb"
    char *firmware_version  ; // Версия проекта   // "1.0.0"
    char *firmware_project  ; // Название проекта (папка)
    char *firmware_repo     ; // Расположение проекта (сайт, github)
    char *task_info         ; // Информация о задании (ant-lab)
    char *date_build_info   ; // Дата сборки проекта
    char *time_build_info   ; // Время сборки проекта
    char *log_level_info    ; // Уровень лога (LOG_LEVEL) в проекте
} firmware_info_t;

// Возвращает информацию о проекте
void firmware_get_info(firmware_info_t *info);


