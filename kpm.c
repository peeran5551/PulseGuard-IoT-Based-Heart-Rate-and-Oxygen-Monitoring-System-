#include <LPC21xx.h>
#include "project_pg.h"

static const u8 keypad_lut[4][4] = {
    { '1', '2', '3', 'A' },
    { '4', '5', '6', 'B' },
    { '7', '8', '9', 'C' },
    { '*', '0', '=', 'D' }
};

void init_kpm(void)
{
    IODIR1 |= KPM_ROW_MASK;
    IOSET1 = KPM_ROW_MASK;
}

static u8 key_pressed(void)
{
    return ((IOPIN1 & KPM_COL_MASK) != KPM_COL_MASK) ? 1U : 0U;
}

static u8 find_row(void)
{
    u8 row;

    for (row = 0U; row < 4U; ++row)
    {
        IOSET1 = KPM_ROW_MASK;
        IOCLR1 = BIT(KPM_ROW_SHIFT + row);
        delay_us(20U);
        if (key_pressed() != 0U)
        {
            return row;
        }
    }
    IOSET1 = KPM_ROW_MASK;
    return 4U;
}

static u8 find_column(void)
{
    u8 column;

    for (column = 0U; column < 4U; ++column)
    {
        if ((IOPIN1 & BIT(KPM_COL_SHIFT + column)) == 0U)
        {
            return column;
        }
    }
    return 4U;
}

u8 keyscan(void)
{
    u8 row;
    u8 column;

    while (key_pressed() == 0U)
    {
    }
    delay_ms(20U);

    row = find_row();
    column = find_column();
    while (key_pressed() != 0U)
    {
    }
    IOSET1 = KPM_ROW_MASK;
    delay_ms(20U);

    if ((row >= 4U) || (column >= 4U))
    {
        return 0U;
    }
    return keypad_lut[row][column];
}

u32 ReadNum(void)
{
    u8 key;
    u8 digits = 0U;
    u32 value = 0U;

    cmdlcd(LCD_LINE2);
    while (1)
    {
        key = keyscan();
        if ((key >= '0') && (key <= '9'))
        {
            if (digits < 4U)
            {
                value = (value * 10U) + (u32)(key - '0');
                ++digits;
                charlcd(key);
            }
        }
        else if ((key == '*') && (digits != 0U))
        {
            value /= 10U;
            --digits;
            cmdlcd(LCD_LINE2);
            strlcd("                ");
            cmdlcd(LCD_LINE2);
            u32lcd(value);
        }
        else if (key == '=')
        {
            return value;
        }
    }
}
