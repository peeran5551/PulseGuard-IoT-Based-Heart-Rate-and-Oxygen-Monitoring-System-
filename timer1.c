#include <LPC21xx.h>
#include "project_pg.h"

volatile u32 elapsed_seconds = 0U;

void timer1_isr(void) __irq
{
    T1IR = BIT(0);                 /* Clear MR0 interrupt first. */
    ++elapsed_seconds;
    VICVectAddr = 0U;
}

void timer1_init(void)
{
    /* PCLK=15 MHz; PR=14999 gives a 1 ms counter tick; MR0=1000 is 1 s. */
    T1TCR = 0x02U;
    T1PR = 14999U;
    T1MR0 = 1000U;
    T1MCR = 0x03U;                 /* Interrupt and reset on MR0. */
    T1IR = 0xFFU;

    VICIntSelect &= ~BIT(5);
    VICVectAddr5 = (u32)timer1_isr;
    VICVectCntl5 = 0x20U | 5U;
    VICIntEnable |= BIT(5);
    T1TCR = 0x01U;
}
