#include "pi-task.h"
#include "pico/stdlib.h"
#include "systime/systime.h"

// 585 тактов на один член ряда при 125 МГц — около 4,68 мкс.
// 100 членов занимают около 468 мкс, то есть меньше допустимых 0,5 мс.
#define PI_TERMS_PER_CALL 100

static pi_state_t pi_state = PI_STATE_NOT_STARTED;

static uint32_t pi_k;
static uint32_t pi_terms;

static double pi_sum;
static double pi_sign;
static double pi_result;

static uint64_t pi_start_us;
static uint64_t pi_end_us;


void pi_task_init(void)
{
    pi_state = PI_STATE_NOT_STARTED;

    pi_k = 0;
    pi_terms = 0;

    pi_sum = 0.0;
    pi_sign = 1.0;
    pi_result = 0.0;

    pi_start_us = 0;
    pi_end_us = 0;
}


bool pi_task_start(uint32_t terms)
{
    // Нельзя запускать новый расчёт, пока предыдущий ещё идёт.
    if (pi_state == PI_STATE_RUNNING)
        return false;

    pi_k = 0;
    pi_terms = terms;

    pi_sum = 0.0;
    pi_sign = 1.0;
    pi_result = 0.0;

    pi_start_us = systime_us();
    pi_end_us = 0;

    pi_state = PI_STATE_RUNNING;

    return true;
}


void pi_task_handle(void)
{
    // Если расчёт не запущен, делать нечего.
    if (pi_state != PI_STATE_RUNNING)
        return;

    // Определяем конец очередной порции.
    uint32_t end = pi_k + PI_TERMS_PER_CALL;

    // Проверяем переполнение и выход за пределы расчёта.
    if (end < pi_k || end > pi_terms)
        end = pi_terms;

    // Вычисляем очередную порцию членов ряда Лейбница.
    for (; pi_k < end; pi_k++)
    {
        pi_sum += pi_sign / (2.0 * pi_k + 1.0);
        pi_sign = -pi_sign;
    }

    // Все члены рассчитаны.
    if (pi_k == pi_terms)
    {
        pi_result = 4.0 * pi_sum;

        pi_end_us = systime_us();

        pi_state = PI_STATE_DONE;
    }
}


pi_state_t pi_task_get_state(void)
{
    return pi_state;
}


bool pi_task_get_result(double *result, uint64_t *time_us)
{
    // Результат можно получить только после завершения расчёта.
    if (pi_state != PI_STATE_DONE)
        return false;

    *result = pi_result;
    *time_us = pi_end_us - pi_start_us;

    return true;
}