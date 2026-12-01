#include <LPC21xx.h>
#include "project_pg.h"

#define EEPROM_CMD_READ       0x03U
#define EEPROM_CMD_WRITE      0x02U
#define EEPROM_CMD_WREN       0x06U
#define EEPROM_CMD_WRDI       0x04U
#define EEPROM_CMD_RDSR       0x05U
#define EEPROM_STATUS_WIP     0x01U

static void eeprom_select(void)
{
    IOCLR0 = BIT(EEPROM_CS_PIN);
}

static void eeprom_deselect(void)
{
    IOSET0 = BIT(EEPROM_CS_PIN);
}

static u8 eeprom_command(u8 command)
{
    u8 discard;

    eeprom_select();
    if (spi0_transfer(command, &discard) == 0U)
    {
        eeprom_deselect();
        return 0U;
    }
    eeprom_deselect();
    return 1U;
}

static u8 eeprom_wait_ready(u32 timeout_ms)
{
    u8 discard;
    u8 status;

    while (timeout_ms-- != 0U)
    {
        eeprom_select();
        if ((spi0_transfer(EEPROM_CMD_RDSR, &discard) != 0U) &&
            (spi0_transfer(0xFFU, &status) != 0U))
        {
            eeprom_deselect();
            if ((status & EEPROM_STATUS_WIP) == 0U)
            {
                return 1U;
            }
        }
        else
        {
            eeprom_deselect();
            return 0U;
        }
        delay_ms(1U);
    }
    return 0U;
}

u8 eeprom_read_byte(u16 address, u8 *value)
{
    u8 discard;
    u8 ok;

    if (value == 0)
    {
        return 0U;
    }
    eeprom_select();
    ok = spi0_transfer(EEPROM_CMD_READ, &discard);
    ok &= spi0_transfer((u8)(address >> 8), &discard);
    ok &= spi0_transfer((u8)address, &discard);
    ok &= spi0_transfer(0xFFU, value);
    eeprom_deselect();
    return ok;
}

u8 eeprom_write_byte(u16 address, u8 value)
{
    u8 discard;
    u8 ok;

    if (eeprom_command(EEPROM_CMD_WREN) == 0U)
    {
        return 0U;
    }
    eeprom_select();
    ok = spi0_transfer(EEPROM_CMD_WRITE, &discard);
    ok &= spi0_transfer((u8)(address >> 8), &discard);
    ok &= spi0_transfer((u8)address, &discard);
    ok &= spi0_transfer(value, &discard);
    eeprom_deselect();
    if ((ok == 0U) || (eeprom_wait_ready(20U) == 0U))
    {
        return 0U;
    }
    return eeprom_command(EEPROM_CMD_WRDI);
}
