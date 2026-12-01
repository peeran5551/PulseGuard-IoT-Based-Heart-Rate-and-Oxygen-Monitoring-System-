#include <LPC21xx.h>
#include "project_pg.h"

void Init_SPI0(void)
{
    PINSEL0 = (PINSEL0 & ~SPI0_PINSEL_MASK) | SPI0_PINSEL_VALUE;
    IODIR0 |= BIT(EEPROM_CS_PIN);
    IOSET0 = BIT(EEPROM_CS_PIN);
    S0SPCCR = SPI0_CLOCK_DIVIDER;      /* 15 MHz / 14 = about 1.07 MHz. */
    S0SPCR = BIT(5) | 0x18U;           /* Master, mode 3, MSB first. */
}

u8 spi0_transfer(u8 tx, u8 *rx)
{
    u32 timeout = SPI_TIMEOUT_LOOPS;

    if (rx == 0)
    {
        return 0U;
    }
    S0SPDR = tx;
    while ((S0SPSR & BIT(7)) == 0U)
    {
        if (timeout-- == 0U)
        {
            return 0U;
        }
    }
    *rx = (u8)S0SPDR;
    return 1U;
}
