#include "profiling/profiling.h"

#include "pico/stdlib.h"
#include "systime/systime.h"

typedef struct
{
    const char *name;
    uint32_t count;
    uint32_t sum_us;
    uint32_t max_us;
    uint32_t start_us;
    bool running;
    bool initialized;
} stopwatch_t;

static stopwatch_t stopwatches[PROFILING_STOPWATCH_COUNT];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id >= PROFILING_STOPWATCH_COUNT)
        return;

    stopwatches[id].name = name;
    stopwatches[id].count = 0;
    stopwatches[id].sum_us = 0;
    stopwatches[id].max_us = 0;
    stopwatches[id].start_us = 0;
    stopwatches[id].running = false;
    stopwatches[id].initialized = true;
}

#if PROFILING_ENABLED

void profiling_start(uint32_t id)
{
    if (id >= PROFILING_STOPWATCH_COUNT)
        return;

    stopwatch_t *sw = &stopwatches[id];

    if (!sw->initialized || sw->running)
        return;

    sw->start_us = (uint32_t)systime_us();
    sw->running = true;
}

void profiling_stop(uint32_t id)
{
    if (id >= PROFILING_STOPWATCH_COUNT)
        return;

    stopwatch_t *sw = &stopwatches[id];

    if (!sw->initialized || !sw->running)
        return;

    uint32_t elapsed_us = (uint32_t)systime_us() - sw->start_us;

    sw->running = false;
    sw->count++;
    sw->sum_us += elapsed_us;
    
    if (elapsed_us > sw->max_us)
        sw->max_us = elapsed_us;
}

#endif

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_STOPWATCH_COUNT || result == NULL)
        return false;

    stopwatch_t *sw = &stopwatches[id];

    if (!sw->initialized)
        return false;

    result->name = sw->name;
    result->count = sw->count;
    result->mean_us = (sw->count > 0) ? (float)sw->sum_us / sw->count: 0.0f;
    result->max_us = sw->max_us;

    return true;
}

void profiling_reset(void)
{
    for (uint32_t i = 0; i < PROFILING_STOPWATCH_COUNT; i++)
    {
        if (!stopwatches[i].initialized)
            continue;

        stopwatches[i].count = 0;
        stopwatches[i].sum_us = 0;
        stopwatches[i].max_us = 0;
    }
}