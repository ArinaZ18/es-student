#include "api.h"
#include "stdio-text-protocol.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

// Обработчики команд реализованы в main.c
void cmd_info(const command_t *command);
void cmd_uptime(const command_t *command);
void cmd_calc_pi(const command_t *command);
void main_time_exec(const command_t *command);
void main_time_reset(const command_t *command);


// Таблица доступных команд
typedef struct
{
    const char *name;
    const char *help;
    void (*handler)(const command_t *command);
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
        cmd_calc_pi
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
            commands[i].handler(command);
            return;
        }
    }

    // Если команда не найдена
    printf("error: unknown command '%s', try help\n", command->name);
}