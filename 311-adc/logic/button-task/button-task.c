#include "button-task/button-task.h"
#include "platform/platform.h"
#include "systime/systime.h"
#include <stddef.h>

#define DEBOUNCE_TIME_US 20000

typedef enum {
    BUTTON_RELEASED,
    BUTTON_PRESS_CHECK,
    BUTTON_PRESSED,
    BUTTON_RELEASE_CHECK
} button_state_t;

static button_state_t button_state = BUTTON_RELEASED;

static uint64_t state_start_us = 0;
static uint32_t press_count = 0;
static button_task_callback_t on_press_callback = NULL;


void button_task_init(button_task_callback_t on_press)
{
    on_press_callback = on_press;

    button_state = BUTTON_RELEASED;
    state_start_us = systime_us();
    press_count = 0;
}


void button_task_handle(void)
{
    // Кнопка нажата — на выводе 0.
    bool button_level = !platform_button_read();

    uint64_t now_us = systime_us();

    switch (button_state)
    {
        case BUTTON_RELEASED:
            if (!button_level)
            {
                state_start_us = now_us;
                button_state = BUTTON_PRESS_CHECK;
            }
            break;

        case BUTTON_PRESS_CHECK:
            if (button_level)
            {
                // Кнопка отпущена раньше 20 мс — дребезг.
                button_state = BUTTON_RELEASED;
            }
            else if (now_us - state_start_us >= DEBOUNCE_TIME_US)
            {
                // Подтвердили нажатие.
                button_state = BUTTON_PRESSED;
                press_count++;
                if (on_press_callback != NULL)
                {
                    on_press_callback();
                }
            }
            break;

        case BUTTON_PRESSED:
            if (button_level)
            {
                state_start_us = now_us;
                button_state = BUTTON_RELEASE_CHECK;
            }
            break;

        case BUTTON_RELEASE_CHECK:
            if (!button_level)
            {
                // Кнопка снова нажата — отпускание было дребезгом.
                button_state = BUTTON_PRESSED;
            }
            else if (now_us - state_start_us >= DEBOUNCE_TIME_US)
            {
                // Подтвердили отпускание.
                button_state = BUTTON_RELEASED;
            }
            break;
    }
}


bool button_task_is_pressed(void)
{
    return button_state == BUTTON_PRESSED ||
           button_state == BUTTON_RELEASE_CHECK;
}


uint32_t button_task_get_press_count(void)
{
    return press_count;
}


