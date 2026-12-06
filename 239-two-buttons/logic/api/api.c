#include "api/api.h"
#include "api-commands.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>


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

        for (uint32_t i = 0; i < api_command_count; i++)
        {
            printf("%-16s %s\n",
                   api_commands[i].name,
                   api_commands[i].help);
        }

        return;
    }

    // Ищем команду в таблице
    for (uint32_t i = 0; i < api_command_count; i++)
    {
        if (strcmp(command->name, api_commands[i].name) == 0)
        {
            api_commands[i].callback(command);
            return;
        }
    }

    // Если команда не найдена
    printf("error: unknown command '%s', try help\n", command->name);
}