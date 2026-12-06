#include "api.h"
#include "led-task.h"
#include "button-task.h"
#include "stdio_text_protocol/stdio-text-protocol.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>
#include "button-task.h"
#include "pi-task.h"
#include "profiling/profiling.h"
#include "firmware.h"
#include "device/device.h"

// Обработчики команд реализованы в main.c
void cmd_info(const command_t *command);
void cmd_uptime(const command_t *command);
void cmd_calc_pi(uint32_t terms);
static void api_cmd_button(const command_t *command);
static void api_cmd_pi_start(const command_t *command);
static void api_cmd_pi(const command_t *command);
static void api_cmd_info(const command_t *command);
static void api_cmd_profiling(const command_t *command);
static void api_cmd_profiling_reset(const command_t *command);

// Таблица доступных команд
typedef struct
{
    const char *name;
    const char *help;
    void (*callback)(const command_t *command);
} api_command_t;


static const api_command_t commands[] = {
    {"info", "device information", api_cmd_info},
    {
        "uptime",
        "time since reset",
        cmd_uptime
    },
    {"pi_start", "start pi calculation", api_cmd_pi_start},
    {"pi", "show pi calculation state or result", api_cmd_pi},
    {"led_enable", "enable LED", api_cmd_led_enable},
    {"led_disable", "disable LED", api_cmd_led_disable},
    {"led_period", "set LED period", api_cmd_led_period},
    {"led_blink", "blink LED", api_cmd_led_blink},
    {"button", "button state and press count", api_cmd_button},
    {"profiling", "show profiling statistics", api_cmd_profiling},
    {"profiling_reset", "reset profiling statistics", api_cmd_profiling_reset},
};

static void api_led_print_state(void)
{
    led_state_t state = led_task_get_state();

    if (state == LED_STATE_ON)
        printf("led: on, period %lu ms\n",
               (unsigned long)led_task_get_period_ms());

    else if (state == LED_STATE_OFF)
        printf("led: off, period %lu ms\n",
               (unsigned long)led_task_get_period_ms());

    else if (state == LED_STATE_BLINK)
        printf("led: blink, period %lu ms\n",
               (unsigned long)led_task_get_period_ms());
}

static void api_cmd_led_enable(const command_t *command)
{
    if (command->argc != 0) {
        printf("error: usage led_enable\n");
        return;
    }

    led_task_set_state(LED_STATE_ON);
    api_led_print_state();
}

static void api_cmd_led_disable(const command_t *command)
{
    if (command->argc != 0) {
        printf("error: usage led_disable\n");
        return;
    }

    led_task_set_state(LED_STATE_OFF);
    api_led_print_state();
}

static void api_cmd_led_blink(const command_t *command)
{
    if (command->argc != 0) {
        printf("error: usage led_blink\n");
        return;
    }

    led_task_set_state(LED_STATE_BLINK);
    api_led_print_state();
}

static void api_cmd_led_period(const command_t *command)
{
    if (command->argc != 1) {
        printf("error: usage led_period <period_ms>\n");
        return;
    }

    const char *str = command->argv[0];

    if (str == NULL || *str == '\0') {
        printf("error: usage led_period <period_ms>\n");
        return;
    }

    // Проверяем, что введены только цифры
    for (const char *p = str; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') {
            printf("error: usage led_period <period_ms>\n");
            return;
        }
    }

    char *end;
    errno = 0;
    unsigned long period = strtoul(str, &end, 10);

    if (errno == ERANGE || *end != '\0' || period > UINT32_MAX) {
        printf("error: invalid period_ms\n");
        return;
    }

    if (period == 0) {
        printf("error: period_ms must be greater than 0\n");
        return;
    }

    led_task_set_period_ms((uint32_t)period);
    api_led_print_state();
}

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

static void api_cmd_button(const command_t *command)
{
    (void)command;

    if (button_task_is_pressed())
    {
        printf("button: pressed, presses %lu\n",
               (unsigned long)button_task_get_press_count());
    }
    else
    {
        printf("button: released, presses %lu\n",
               (unsigned long)button_task_get_press_count());
    }
}

static bool api_parse_u32(const char *str, uint32_t *value)
{
    if (str == NULL || *str == '\0')
        return false;

    uint32_t result = 0;

    for (const char *p = str; *p != '\0'; p++)
    {
        if (*p < '0' || *p > '9')
            return false;

        uint32_t digit = (uint32_t)(*p - '0');

        if (result > (UINT32_MAX - digit) / 10)
            return false;

        result = result * 10 + digit;
    }

    *value = result;
    return true;
}

#define PI_DEFAULT_TERMS 1000000

static void api_cmd_pi_start(const command_t *command)
{
    uint32_t terms = PI_DEFAULT_TERMS;

    if (command->argc > 1)
    {
        printf("error: usage pi_start [<terms>]\n");
        return;
    }

    if (command->argc == 1)
    {
        if (!api_parse_u32(command->argv[0], &terms))
        {
            printf("error: usage pi_start [<terms>]\n");
            return;
        }

        if (terms == 0)
        {
            printf("error: terms must be greater than 0\n");
            return;
        }
    }

    if (!pi_task_start(terms))
    {
        printf("error: pi is busy\n");
        return;
    }

    printf("pi: started, %lu terms\n", (unsigned long)terms);
}

static void api_cmd_pi(const command_t *command)
{
    (void)command;

    pi_state_t state = pi_task_get_state();

    switch (state)
    {
        case PI_STATE_NOT_STARTED:
            printf("pi: not started\n");
            break;

        case PI_STATE_RUNNING:
            printf("pi: running\n");
            break;

        case PI_STATE_DONE:
        {
            double result;
            uint64_t time_us;

            if (pi_task_get_result(&result, &time_us))
            {
                printf("pi: %.9f in %llu ms\n",
                       result,
                       (unsigned long long)(time_us / 1000));
            }
            break;
        }
    }
}

static void api_cmd_info(const command_t *command)
{
    (void)command;

    device_info_t info;
    device_get_info(&info);

    printf("project: %s\n", FIRMWARE_PROJECT);
    printf("repo: %s\n", FIRMWARE_REPO);
    printf("board: %s\n", info.board);
    printf("serial: %s\n", info.serial_number);

    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",
           (unsigned)info.manufacturer,
           (unsigned)info.part,
           (unsigned)info.revision);

    printf("pico-sdk: %s\n", info.sdk_version);
}

static void api_cmd_profiling(const command_t *command)
{
    (void)command;

    #if !PROFILING_ENABLED
    printf("profiling is disabled in this build\n");
    #else
    for (uint32_t i = 0; i < PROFILING_STOPWATCH_COUNT; i++)
    {
        profiling_result_t result;

        if (!profiling_get(i, &result))
            continue;

        printf("%-10s count %-10lu mean %.2f us  max %lu us\n",
               result.name,
               (unsigned long)result.count,
               (double)result.mean_us,
               (unsigned long)result.max_us);
    }
#endif
}
static void api_cmd_profiling_reset(const command_t *command)
{
    (void)command;

    profiling_reset();
}
