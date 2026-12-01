#include <LPC21xx.h>
#include "project_pg.h"

volatile u8 menu_request = 0U;

void eint0_isr(void) __irq
{
    /* Keep an IRQ bounded: the keypad/UI belongs in the foreground loop. */
    menu_request = 1U;
    EXTINT = BIT(0);
    VICVectAddr = 0U;
}

void enable_Eint0(void)
{
    PINSEL1 = (PINSEL1 & ~EINT0_PINSEL_MASK) | EINT0_PINSEL_VALUE;
    EXTMODE |= BIT(0);             /* Edge-sensitive. */
    EXTPOLAR &= ~BIT(0);           /* Falling edge from a pull-up switch. */
    EXTINT = BIT(0);               /* Clear a pending edge before enabling. */

    VICIntSelect &= ~BIT(EINT0_VIC_CHANNEL);
    VICVectAddr1 = (u32)eint0_isr;
    VICVectCntl1 = 0x20U | EINT0_VIC_CHANNEL;
    VICIntEnable |= BIT(EINT0_VIC_CHANNEL);
}
