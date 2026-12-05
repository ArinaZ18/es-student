#include "led-task.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"


static uint32_t led_period_ms = 1000;
const uint LED_PIN = 25;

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

bool period_elapsed(uint64_t *last_toggle_us, uint64_t period_us)
{
    uint64_t now_us = time_us_64();

    if (now_us - *last_toggle_us < period_us) {
        return false;
    }

    // Следующее срабатывание отсчитывается от прошлого, а не от «сейчас»
    *last_toggle_us += period_us;

    // Отстали больше чем на период: не догонять, а начать отсчёт заново
    if (now_us - *last_toggle_us >= period_us) {
        *last_toggle_us = now_us;
    }

    return true;
}

void led_task_init(void)
{
    // настраиваем вывод светодиода, период 1000 мс, состояние «мигает»
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    led_is_on = false;
    gpio_put(LED_PIN, led_is_on);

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
        gpio_put(LED_PIN, led_is_on);
    }
    else if (led_state == LED_STATE_ON)
    {
        led_is_on = true;
        gpio_put(LED_PIN, led_is_on);
    }
    else if (led_state == LED_STATE_BLINK)
    {
        led_is_on = !led_is_on;
        gpio_put(LED_PIN, led_is_on);
        last_toggle_us = time_us_64();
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
            if (period_elapsed(&last_toggle_us, led_period_ms * 1000 / 2))
            {
                led_is_on = !led_is_on;
                gpio_put(LED_PIN, led_is_on);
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