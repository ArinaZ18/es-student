#pragma once

#include "pico/stdlib.h"

static void clk_sys_set(uint32_t khz);

void clk_info(void);

void uptime(void);

void clk_sys_low(void);

void clk_sys_default(void);