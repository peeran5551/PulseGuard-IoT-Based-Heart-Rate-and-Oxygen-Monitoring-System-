#include <LPC21xx.h>
#include "project_pg.h"

static u8 i2c_wait_for_si(void)
{
    u32 timeout = I2C_TIMEOUT_LOOPS;

    while ((I2CONSET & BIT(3)) == 0U)
    {
        if (timeout-- == 0U)
        {
            return 0U;
        }
    }
    return 1U;
}

static u8 i2c_status_is(u8 expected_a, u8 expected_b)
{
    u8 status = (u8)(I2STAT & 0xF8U);
    return ((status == expected_a) || (status == expected_b)) ? 1U : 0U;
}

void init_i2c(void)
{
    PINSEL0 = (PINSEL0 & ~I2C0_PINSEL_MASK) | I2C0_PINSEL_VALUE;
    I2SCLL = I2C0_SCL_LOW;
    I2SCLH = I2C0_SCL_HIGH;
    I2CONCLR = 0x6CU;
    I2CONSET = BIT(6);
}

u8 i2c_start(void)
{
    I2CONSET = BIT(5);
    if (i2c_wait_for_si() == 0U)
    {
        i2c_stop();
        return 0U;
    }
    I2CONCLR = BIT(5);
    return i2c_status_is(0x08U, 0x10U);
}

u8 i2c_restart(void)
{
    	I2CONSET=BIT(5);
		I2CONCLR=BIT(3);
		if(i2c_wait_for_si()==0U)
		{
		i2c_stop();
		return 0;
		}
		I2CONCLR=BIT(5);
		return i2c_status_is(0x08U,0x10U);
}

u8 i2c_write(u8 value)
{
    I2DAT = value;
    I2CONCLR = BIT(3);
    if (i2c_wait_for_si() == 0U)
    {
        i2c_stop();
        return 0U;
    }
    return i2c_status_is(0x18U, 0x28U) || i2c_status_is(0x40U, 0x28U);
}

void i2c_stop(void)
{
    I2CONSET = BIT(4);
    I2CONCLR = BIT(3) | BIT(2);
}

u8 i2c_read(u8 acknowledge, u8 *value)
{
    u8 status;

    if (value == 0)
    {
        return 0U;
    }
    if (acknowledge != 0U)
    {
        I2CONSET = BIT(2);
    }
    else
    {
        I2CONCLR = BIT(2);
    }
    I2CONCLR = BIT(3);
    if (i2c_wait_for_si() == 0U)
    {
        i2c_stop();
        return 0U;
    }
    status = (u8)(I2STAT & 0xF8U);
    if (((acknowledge != 0U) && (status != 0x50U)) ||
        ((acknowledge == 0U) && (status != 0x58U)))
    {
        return 0U;
    }
    *value = (u8)I2DAT;
    return 1U;
}
