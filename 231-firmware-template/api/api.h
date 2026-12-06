#pragma once

#include "stdio-text-protocol/stdio-text-protocol.h"

static void api_cmd_led_enable(const command_t *command);
static void api_cmd_led_disable(const command_t *command);
static void api_cmd_led_period(const command_t *command);
static void api_cmd_led_blink(const command_t *command);


void api_handle(const command_t *command);


static void api_cmd_calc_pi(const command_t *command);