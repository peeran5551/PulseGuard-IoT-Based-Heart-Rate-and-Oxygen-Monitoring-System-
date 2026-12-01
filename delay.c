#include "project_pg.h"

/*
 * These are coarse boot/UI delays. They deliberately use volatile counters so
 * the loops cannot disappear at higher optimisation levels. They are not a
 * scheduler; periodic work is driven by Timer1.
 */
void delay_us(u32 us)
{
    volatile u32 loops;

    while (us-- != 0U)
    {
        for (loops = 0U; loops < 12U; ++loops)
        {
        }
    }
}

void delay_ms(u32 ms)
{
    while (ms-- != 0U)
    {
        delay_us(1000U);
    }
}

void delay_s(u32 seconds)
{
    while (seconds-- != 0U)
    {
        delay_ms(1000U);
    }
}
