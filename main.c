#include <LPC21xx.h>
#include <stdio.h>
#include "project_pg.h"

u16 upload_interval_s = DEFAULT_UPLOAD_INTERVAL_S;

static u8 settings_are_valid(u8 minimum_hr, u8 maximum_hr, u8 minimum_spo2,
                             u16 interval)
{
    return ((minimum_hr >= 30U) && (minimum_hr <= 200U) &&
            (maximum_hr > minimum_hr) && (maximum_hr <= 220U) &&
            (minimum_spo2 >= 70U) && (minimum_spo2 <= 100U) &&
            (interval >= MIN_UPLOAD_INTERVAL_S) &&
            (interval <= MAX_UPLOAD_INTERVAL_S)) ? 1U : 0U;
}

static void save_default_settings(void)
{
    (void)eeprom_write_byte(HR_MIN_ADDR, DEFAULT_HR_MIN);
    (void)eeprom_write_byte(HR_MAX_ADDR, DEFAULT_HR_MAX);
    (void)eeprom_write_byte(SPO2_MIN_ADDR, DEFAULT_SPO2_MIN);
    (void)eeprom_write_byte(TIME_LSB_ADDR, (u8)DEFAULT_UPLOAD_INTERVAL_S);
    (void)eeprom_write_byte(TIME_MSB_ADDR, (u8)(DEFAULT_UPLOAD_INTERVAL_S >> 8));
}

static void load_settings(void)
{
    u8 saved_hr_min;
    u8 saved_hr_max;
    u8 saved_spo2_min;
    u8 interval_lsb;
    u8 interval_msb;
    u16 saved_interval;

    if ((eeprom_read_byte(HR_MIN_ADDR, &saved_hr_min) == 0U) ||
        (eeprom_read_byte(HR_MAX_ADDR, &saved_hr_max) == 0U) ||
        (eeprom_read_byte(SPO2_MIN_ADDR, &saved_spo2_min) == 0U) ||
        (eeprom_read_byte(TIME_LSB_ADDR, &interval_lsb) == 0U) ||
        (eeprom_read_byte(TIME_MSB_ADDR, &interval_msb) == 0U))
    {
        hr_min = DEFAULT_HR_MIN;
        hr_max = DEFAULT_HR_MAX;
        spo2_min = DEFAULT_SPO2_MIN;
        upload_interval_s = DEFAULT_UPLOAD_INTERVAL_S;
        return;
    }

    saved_interval = (u16)interval_lsb | ((u16)interval_msb << 8);
    if (settings_are_valid(saved_hr_min, saved_hr_max, saved_spo2_min,
                           saved_interval) == 0U)
    {
        hr_min = DEFAULT_HR_MIN;
        hr_max = DEFAULT_HR_MAX;
        spo2_min = DEFAULT_SPO2_MIN;
        upload_interval_s = DEFAULT_UPLOAD_INTERVAL_S;
        save_default_settings();
        return;
    }

    hr_min = saved_hr_min;
    hr_max = saved_hr_max;
    spo2_min = saved_spo2_min;
    upload_interval_s = saved_interval;
}

static u8 deadline_reached(u32 now, u32 deadline)
{
    return (((s32)(now - deadline)) >= 0) ? 1U : 0U;
}

int main(void)
{
    u8 sensor_ready;
    u8 wifi_ready;
    u32 next_upload;

    VPBDIV = 0x00U;                /* Explicitly select PCLK = CCLK/4. */
    IODIR0 |= BIT(LCD_BUZZER_PIN);
    IOCLR0 = BIT(LCD_BUZZER_PIN);

    init_i2c();
    Init_SPI0();
    lcd_init();
    init_kpm();
    InitUART0();
    enable_Eint0();
    timer1_init();

    cmdlcd(LCD_CLEAR);
    strlcd("PulseGuard");
    cmdlcd(LCD_LINE2);
    strlcd("Starting...");
    delay_ms(1500U);

    load_settings();
    sensor_ready = max30102_init();
    display();
    wifi_ready = esp01_connectAP();
    next_upload = elapsed_seconds + (u32)upload_interval_s;

    while (1)
    {
        if (menu_request != 0U)
        {
            menu_request = 0U;
            settings_menu();
            display();
            next_upload = elapsed_seconds + (u32)upload_interval_s;
        }

        if (sensor_ready == 0U)
        {
            cmdlcd(LCD_CLEAR);
            strlcd("MAX30102 Not Found");
            delay_ms(1000U);
            sensor_ready = max30102_init();
            continue;
        }

        (void)maxsensorread();
        if ((stable_hr != 0U) && (stable_spo2 != 0U) &&
            (deadline_reached(elapsed_seconds, next_upload) != 0U))
        {
            if (wifi_ready == 0U)
            {
                wifi_ready = esp01_connectAP();
            }
            if (wifi_ready != 0U)
            {
                (void)esp01_sendToThingspeak(stable_hr, stable_spo2);
            }
            next_upload = elapsed_seconds + (u32)upload_interval_s;
        }
    }
}
