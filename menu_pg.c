#include <LPC21xx.h>
#include "project_pg.h"

u8 hr_min = DEFAULT_HR_MIN;
u8 hr_max = DEFAULT_HR_MAX;
u8 spo2_min = DEFAULT_SPO2_MIN;
u16 stable_hr = 0U;
u16 stable_spo2 = 0U;

static u8 save_byte(u16 address, u8 value)
{
    if (eeprom_write_byte(address, value) == 0U)
    {
        cmdlcd(LCD_CLEAR);
        strlcd("EEPROM Write Err");
        delay_ms(1500U);
        return 0U;
    }
    return 1U;
}

static void set_hr_lim(void)
{
    u32 input;

    while (1)
    {
        cmdlcd(LCD_CLEAR);
        strlcd("HR Min:");
        input = ReadNum();
        if ((input >= 30U) && (input <= 200U))
        {
            hr_min = (u8)input;
            if (save_byte(HR_MIN_ADDR, hr_min) != 0U) break;
        }
        else
        {
            cmdlcd(LCD_CLEAR);
            strlcd("Invalid Value");
            delay_ms(1000U);
        }
    }

    while (1)
    {
        cmdlcd(LCD_CLEAR);
        strlcd("HR Max:");
        input = ReadNum();
        if ((input > hr_min) && (input <= 220U))
        {
            hr_max = (u8)input;
            if (save_byte(HR_MAX_ADDR, hr_max) != 0U) break;
        }
        else
        {
            cmdlcd(LCD_CLEAR);
            strlcd("Invalid Value");
            delay_ms(1000U);
        }
    }
}

static void set_spo2_lim(void)
{
    u32 input;

    while (1)
    {
        cmdlcd(LCD_CLEAR);
        strlcd("SpO2 Min:");
        input = ReadNum();
        if ((input >= 70U) && (input <= 100U))
        {
            spo2_min = (u8)input;
            if (save_byte(SPO2_MIN_ADDR, spo2_min) != 0U) break;
        }
        else
        {
            cmdlcd(LCD_CLEAR);
            strlcd("Invalid SpO2");
            delay_ms(1000U);
        }
    }
}

static void set_upload_interval(void)
{
    u32 input;

    while (1)
    {
        cmdlcd(LCD_CLEAR);
        strlcd("Upload sec:");
        input = ReadNum();
        if ((input >= MIN_UPLOAD_INTERVAL_S) && (input <= MAX_UPLOAD_INTERVAL_S))
        {
            upload_interval_s = (u16)input;
            if ((save_byte(TIME_LSB_ADDR, (u8)upload_interval_s) != 0U) &&
                (save_byte(TIME_MSB_ADDR, (u8)(upload_interval_s >> 8)) != 0U))
            {
                break;
            }
        }
        else
        {
            cmdlcd(LCD_CLEAR);
            strlcd("15..3600 sec");
            delay_ms(1000U);
        }
    }
}

void settings_menu(void)
{
    u8 key;

    while (1)
    {
        cmdlcd(LCD_CLEAR);
        strlcd("1.HR 2.SpO2");
        cmdlcd(LCD_LINE2);
        strlcd("3.Time D.Exit");
        key = keyscan();
        if (key == '1')
        {
            set_hr_lim();
        }
        else if (key == '2')
        {
            set_spo2_lim();
        }
        else if (key == '3')
        {
            set_upload_interval();
        }
        else if (key == 'D')
        {
            return;
        }
    }
}

void display(void)
{
    cmdlcd(LCD_CLEAR);
    strlcd("H:");
    u32lcd(hr_min);
    charlcd('-');
    u32lcd(hr_max);
    strlcd(" S:");
    u32lcd(spo2_min);
    cmdlcd(LCD_LINE2);
    strlcd("Upload:");
    u32lcd(upload_interval_s);
    strlcd("s");
    delay_ms(1000U);
}
