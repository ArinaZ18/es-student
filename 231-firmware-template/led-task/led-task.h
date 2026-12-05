#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    LED_STATE_OFF,
    LED_STATE_ON,
    LED_STATE_BLINK,
} led_state_t;

bool period_elapsed(uint64_t *last_us, uint64_t period_us);
void led_task_init(void);
void led_task_handle(void);

void led_task_set_state(led_state_t state);
led_state_t led_task_get_state(void);

// false — период не принят
bool led_task_set_period_ms(uint32_t period_ms);


void led_task_set_state(led_state_t state);
void led_task_set_period(uint32_t period_ms);
uint32_t led_task_get_period_ms(void);
led_state_t led_task_get_state(void);