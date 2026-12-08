#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>

#include "led-task/led-task.h"
#include "button-task/button-task.h"
#include "stdio-text-protocol/stdio-text-protocol.h"
#include "api/api.h"
#include "profiling/profiling.h"
#include "pi-task/pi-task.h"
#include "logging/log.h"
#include "firmware.h"
#include "platform/platform.h"
#include "telemetry-task/telemetry-task.h"

volatile double pi_result;

typedef enum
{
    PROFILING_LOOP,
    PROFILING_COMMAND,
    PROFILING_LED,
    PROFILING_BUTTON,
    PROFILING_PI,
    PROFILING_TELEMETRY
} profiling_id_t;


// Проверка и преобразование строки в uint32_t
bool parse_u32(const char *str, uint32_t *value)
{
    if (str == NULL || *str == '\0')
    {
        return false;
    }

    // Разрешаем только десятичные цифры
    for (const char *p = str; *p != '\0'; p++)
    {
        if (*p < '0' || *p > '9')
        {
            return false;
        }
    }

    char *end;
    errno = 0;

    unsigned long number = strtoul(str, &end, 10);

    if (errno == ERANGE || *end != '\0' || number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;
    return true;
}


int main(void)
{
    platform_init();

    stdio_text_protocol_init();

    LOG_INF("%s %s\n", FIRMWARE_NAME, FIRMWARE_VERSION);

    led_task_init();
    button_task_init(led_task_next_state);
    pi_task_init();
    telemetry_task_init(api_print_telemetry);

    profiling_stopwatch_init(PROFILING_LOOP, "loop");
    profiling_stopwatch_init(PROFILING_COMMAND, "command");
    profiling_stopwatch_init(PROFILING_LED, "led");
    profiling_stopwatch_init(PROFILING_BUTTON, "button");
    profiling_stopwatch_init(PROFILING_PI, "pi");
    profiling_stopwatch_init(PROFILING_TELEMETRY, "telemetry");

    while (1)
    {
        profiling_start(PROFILING_LOOP);

        profiling_start(PROFILING_COMMAND);
        const command_t *command = stdio_text_protocol_handle();

        if (command != NULL)
            api_handle(command);
        profiling_stop(PROFILING_COMMAND);

        profiling_start(PROFILING_BUTTON);
        button_task_handle();
        profiling_stop(PROFILING_BUTTON);

        profiling_start(PROFILING_LED);
        led_task_handle();
        profiling_stop(PROFILING_LED);

        profiling_start(PROFILING_PI);
        pi_task_handle();
        profiling_stop(PROFILING_PI);


        profiling_start(PROFILING_TELEMETRY);
        telemetry_task_handle();
        profiling_stop(PROFILING_TELEMETRY);

        profiling_stop(PROFILING_LOOP);
    }
}
