#include <LPC21xx.h>
#include "project_pg.h"

static void lcd_write_bus(u8 value)
{
    IOCLR0 = LCD_DATA_MASK;
    IOSET0 = ((u32)value << LCD_DATA_SHIFT) & LCD_DATA_MASK;
    IOSET0 = BIT(LCD_EN_PIN);
    delay_us(2U);
    IOCLR0 = BIT(LCD_EN_PIN);
    delay_us(50U);
}

void cmdlcd(u8 command)
{
    IOCLR0 = BIT(LCD_RS_PIN) | BIT(LCD_RW_PIN);
    lcd_write_bus(command);
    if ((command == LCD_CLEAR) || (command == 0x02U))
    {
        delay_ms(2U);
    }
}

void charlcd(u8 value)
{
    IOSET0 = BIT(LCD_RS_PIN);
    IOCLR0 = BIT(LCD_RW_PIN);
    lcd_write_bus(value);
}

void strlcd(const char *text)
{
    if (text == 0)
    {
        return;
    }

    while (*text != '\0')
    {
        charlcd((u8)*text++);
    }
}

void u32lcd(u32 value)
{
    u8 digits[10];
    u8 count = 0U;

    if (value == 0U)
    {
        charlcd('0');
        return;
    }

    while ((value != 0U) && (count < sizeof(digits)))
    {
        digits[count++] = (u8)((value % 10U) + (u32)'0');
        value /= 10U;
    }

    while (count != 0U)
    {
        charlcd(digits[--count]);
    }
}

void s32lcd(s32 value)
{
    u32 magnitude;

    if (value < 0)
    {
        charlcd('-');
        magnitude = (u32)(-(value + 1)) + 1U;
    }
    else
    {
        magnitude = (u32)value;
    }
    u32lcd(magnitude);
}

void lcd_init(void)
{
    IODIR0 |= LCD_DATA_MASK | BIT(LCD_RS_PIN) | BIT(LCD_RW_PIN) |
              BIT(LCD_EN_PIN);
    IOCLR0 = LCD_DATA_MASK | BIT(LCD_RS_PIN) | BIT(LCD_RW_PIN) |
              BIT(LCD_EN_PIN);

    delay_ms(20U);
    cmdlcd(0x30U);
    delay_ms(5U);
    cmdlcd(0x30U);
    delay_us(200U);
    cmdlcd(0x30U);
    cmdlcd(LCD_MODE_8BIT_2LINE);
    cmdlcd(LCD_DISPLAY_ON);
    cmdlcd(LCD_CLEAR);
    cmdlcd(LCD_ENTRY_MODE_INC);
}
