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

static button_state_t button_states[PLATFORM_BUTTON_COUNT];
static uint64_t state_start_us[PLATFORM_BUTTON_COUNT];
static uint32_t press_count[PLATFORM_BUTTON_COUNT];
static button_task_callback_t on_press_callbacks[PLATFORM_BUTTON_COUNT];


void button_task_init(platform_button_t button, button_task_callback_t on_press)
{
    on_press_callbacks[button] = on_press;

    button_states[button] = BUTTON_RELEASED;
    state_start_us[button] = systime_us();
    press_count[button] = 0;
}


void button_task_handle(void)
{
    uint64_t now_us = systime_us();

    for (int i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        bool button_level = !platform_button_read((platform_button_t)i);

        switch (button_states[i])
        {
            case BUTTON_RELEASED:
                if (!button_level)
                {
                    state_start_us[i] = now_us;
                    button_states[i] = BUTTON_PRESS_CHECK;
                }
                break;

            case BUTTON_PRESS_CHECK:
                if (button_level)
                {
                    button_states[i] = BUTTON_RELEASED;
                }
                else if (now_us - state_start_us[i] >= DEBOUNCE_TIME_US)
                {
                    button_states[i] = BUTTON_PRESSED;
                    press_count[i]++;
                    if (on_press_callbacks[i] != NULL)
                    {
                        on_press_callbacks[i]();
                    }
                }
                break;

            case BUTTON_PRESSED:
                if (button_level)
                {
                    state_start_us[i] = now_us;
                    button_states[i] = BUTTON_RELEASE_CHECK;
                }
                break;

            case BUTTON_RELEASE_CHECK:
                if (!button_level)
                {
                    button_states[i] = BUTTON_PRESSED;
                }
                else if (now_us - state_start_us[i] >= DEBOUNCE_TIME_US)
                {
                    button_states[i] = BUTTON_RELEASED;
                }
                break;
        }
    }
}


bool button_task_is_pressed(platform_button_t button)
{
    return button_states[button] == BUTTON_PRESSED ||
           button_states[button] == BUTTON_RELEASE_CHECK;
}


uint32_t button_task_get_press_count(platform_button_t button)
{
    return press_count[button];
}


