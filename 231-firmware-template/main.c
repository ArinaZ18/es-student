#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>

#include "led-task.h"
#include "button-task.h"
#include "stdio-text-protocol.h"
#include "api.h"
#include "pico/stdlib.h"
#include "device.h"
#include "profiling/profiling.h"


#define DEFAULT_CALC_PI_TERMS 1000000


volatile double pi_result;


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


// Информация об устройстве
void cmd_info(const command_t *command)
{
    device_info();
}


// Время с момента запуска
void cmd_uptime(const command_t *command)
{
    uint32_t uptime_ms = to_ms_since_boot(get_absolute_time());

    printf("uptime: %llu ms\n", (unsigned long long)uptime_ms);
}


// Расчёт числа PI методом ряда Лейбница
double calc_pi(uint32_t terms)
{
    double sum = 0.0;
    double sign = 1.0;

    for (uint32_t k = 0; k < terms; k++)
    {
        sum += sign / (2.0 * k + 1.0);
        sign = -sign;
    }

    return 4.0 * sum;
}


// Команда расчёта PI
void cmd_calc_pi(uint32_t terms)
{
    absolute_time_t start = get_absolute_time();

    pi_result = calc_pi(terms);

    int64_t spent_us = absolute_time_diff_us(start, get_absolute_time());

    printf("pi: %.9f\n", pi_result);
    printf("time: %llu ms\n", (unsigned long long)(spent_us / 1000));
}

// Среднее и максимальное время итерации superloop
void main_time_exec(const command_t *command)
{
    printf("iteration avg %.2f us, max %u us\n",
           profiling_avg_us(),
           (unsigned)profiling_max_us());
}


// Сброс максимального времени итерации
void main_time_reset(const command_t *command)
{
    profiling_reset_max();
    printf("max reset\n");
}




int main()
{
    stdio_init_all();

    stdio_text_protocol_init();

    led_task_init();
    button_task_init();
    profiling_init();

    while (1)
    {

        // Получаем команду из текстового протокола
        const command_t *command = stdio_text_protocol_handle();

        // Передаём принятую команду API
        if (command != NULL)
        {
            api_handle(command);
        }
        button_task_handle();

        led_task_handle();
        
        profiling_iteration();
    }
}