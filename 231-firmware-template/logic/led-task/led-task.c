#include "led-task/led-task.h"
#include "systime/systime.h"
#include "platform/platform.h"


static uint32_t led_period_ms = 1000;

static led_state_t led_state;
static uint64_t last_toggle_us = 0;
static bool led_is_on = false;

bool led_task_set_period_ms(uint32_t period_ms)
{
    if (period_ms == 0)
        return false;

    led_period_ms = period_ms;
    return true;
}

uint32_t led_task_get_period_ms(void)
{
    return led_period_ms;
}

led_state_t led_task_get_state(void)
{
    return led_state;
}

void led_task_init(void)
{
    // настраиваем вывод светодиода, период 1000 мс, состояние «мигает»

    led_is_on = false;
    platform_led_set(led_is_on);

    led_task_set_state(LED_STATE_BLINK);
}

void led_task_set_state(led_state_t state)
{
    // запоминаем состояние и выполняем действие при входе:
    if (led_state == state)
        return;
    led_state = state;
    // «выключен» — гасим, «горит» — зажигаем, «мигает» — первое переключение сразу
    if (led_state == LED_STATE_OFF)
    {
        led_is_on = false;
        platform_led_set(led_is_on);
    }
    else if (led_state == LED_STATE_ON)
    {
        led_is_on = true;
        platform_led_set(led_is_on);
    }
    else if (led_state == LED_STATE_BLINK)
    {
        led_is_on = !led_is_on;
        platform_led_set(led_is_on);
        last_toggle_us = systime_us();
    }
}

void led_task_handle(void)
{
    switch (led_state)
    {
        case LED_STATE_OFF:
        case LED_STATE_ON:
            break;

        case LED_STATE_BLINK:
            if (systime_period_elapsed(&last_toggle_us, led_period_ms * 1000 / 2))
            {
                led_is_on = !led_is_on;
                platform_led_set(led_is_on);
            }
            break;
    }
}

void led_task_next_state(void)
{
    led_state_t next_state;

    switch (led_task_get_state())
    {
        case LED_STATE_OFF:
            next_state = LED_STATE_ON;
            break;

        case LED_STATE_ON:
            next_state = LED_STATE_BLINK;
            break;

        case LED_STATE_BLINK:
            next_state = LED_STATE_OFF;
            break;

        default:
            next_state = LED_STATE_OFF;
            break;
    }

    led_task_set_state(next_state);
}

void led_task_cycle_period(void)
{
    uint32_t period = led_task_get_period_ms();

    if (period == 250)
        led_task_set_period_ms(500);
    else if (period == 500)
        led_task_set_period_ms(1000);
    else
        led_task_set_period_ms(250);
}