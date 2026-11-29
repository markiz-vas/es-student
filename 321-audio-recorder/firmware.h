//firmware.h // заголовочный файл паспорта прошивки
#pragma once

// Название модуля и его версия
#define FIRMWARE_NAME "es-recorder"
#define FIRMWARE_VERSION "3.2.5"

// Информация о проекте
#define FIRMWARE_PROJECT "321-audio-recorder"
#define FIRMWARE_REPO "https://github.com/markiz-vas/es-student"
#define TASK_INFO "п3.2.5 Запись испытательного сигнала"

// тип со сведениями о проекте: Имя, сайт, задание, время и др.
typedef struct
{
    char *firmware_name     ; // Имя проекта      
    char *firmware_version  ; // Версия проекта   
    char *firmware_project  ; // Название проекта (папка)
    char *firmware_repo     ; // Расположение проекта (сайт, github)
    char *task_info         ; // Информация о задании (ant-lab)
    char *date_build_info   ; // Дата сборки проекта
    char *time_build_info   ; // Время сборки проекта
    char *log_level_info    ; // Уровень лога (LOG_LEVEL) в проекте
} firmware_info_t;

// Возвращает информацию о проекте
void firmware_get_info(firmware_info_t *info);


