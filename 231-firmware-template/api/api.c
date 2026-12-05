#include "api.h"
#include "stdio-text-protocol.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>

// Обработчики команд реализованы в main.c
void cmd_info(const command_t *command);
void cmd_uptime(const command_t *command);
void cmd_calc_pi(uint32_t terms);
void main_time_exec(const command_t *command);
void main_time_reset(const command_t *command);


// Таблица доступных команд
typedef struct
{
    const char *name;
    const char *help;
    void (*callback)(const command_t *command);
} api_command_t;


static const api_command_t commands[] = {
    {
        "info",
        "device passport",
        cmd_info
    },
    {
        "uptime",
        "time since reset",
        cmd_uptime
    },
    {
        "calc_pi",
        "calculate pi: calc_pi [terms]",
        api_cmd_calc_pi
    },
    {
        "main_time_exec",
        "superloop iteration: average and maximum",
        main_time_exec
    },
    {
        "main_time_reset",
        "reset maximum iteration",
        main_time_reset
    },
};


void api_handle(const command_t *command)
{

    // Проверяем, полностью ли принята команда
    if (command->truncated)
    {
        printf("error: command longer than 63 characters or 4 arguments\n");
        return;
    }

    // Команда help обрабатывается отдельно
    if (strcmp(command->name, "help") == 0)
    {
        printf("help             list of commands\n");

        for (uint32_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
        {
            printf("%-16s %s\n", commands[i].name, commands[i].help);
        }

        return;
    }

    // Ищем команду в таблице
    for (uint32_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
    {
        if (strcmp(command->name, commands[i].name) == 0)
        {
            commands[i].callback(command);
            return;
        }
    }

    // Если команда не найдена
    printf("error: unknown command '%s', try help\n", command->name);
}

#define DEFAULT_CALC_PI_TERMS 1000000

static void api_cmd_calc_pi(const command_t *command)
{
    uint32_t terms = DEFAULT_CALC_PI_TERMS;

    if (command->argc > 1)
    {
        printf("error: usage calc_pi [terms]\n");
        return;
    }

    if (command->argc == 1)
    {
        const char *str = command->argv[0];

        // Проверяем, что строка содержит только цифры
        if (str == NULL || *str == '\0')
        {
            printf("error: usage calc_pi [terms]\n");
            return;
        }

        for (const char *p = str; *p != '\0'; p++)
        {
            if (*p < '0' || *p > '9')
            {
                printf("error: usage calc_pi [terms]\n");
                return;
            }
        }

        char *end;
        errno = 0;
        unsigned long number = strtoul(str, &end, 10);

        if (errno == ERANGE || *end != '\0' || number > UINT32_MAX)
        {
            printf("error: usage calc_pi [terms]\n");
            return;
        }

        terms = (uint32_t)number;
    }

    if (terms == 0)
    {
        printf("error: terms must be greater than 0\n");
        return;
    }

    cmd_calc_pi(terms);
}