// device.h

#pragma once
#include <stdint.h>

// константы: имя устройства, версия прошивки, проект, ссылка на репозиторий
#define DEVICE_NAME "es-led-module"
#define FIRMWARE_VERSION "1.1.0"

#define DEVICE_PROJECT "231-firmware-template"
#define DEVICE_REPO "https://github.com/ArinaZ18/es-student.git"
// запасное значение DEVICE_BOARD на случай сборки без определения компилятора
#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

void device_info(void);


extern struct info_t device_card;


typedef struct
{
    const char *project;
    const char *repo;
    const char *board;

    char serial_number[17];

    uint32_t manufacturer;
    uint32_t part;
    uint32_t revision;

    const char *sdk_version;
} device_info_t;

void device_get_info(device_info_t *info);
