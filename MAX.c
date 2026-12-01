#include <LPC21xx.h>
#include "project_pg.h"

static u32 red_buffer[MAX_SAMPLE_COUNT];
static u32 ir_buffer[MAX_SAMPLE_COUNT];

static u8 max30102_write(u8 reg, u8 value)
{
    if ((i2c_start() == 0U) ||
        (i2c_write((u8)(MAX30102_ADDR << 1)) == 0U) ||
        (i2c_write(reg) == 0U) ||
        (i2c_write(value) == 0U))
    {
        i2c_stop();
        return 0U;
    }
    i2c_stop();
    return 1U;
}

u8 max30102_init(void)
{
    if (max30102_write(0x09U, 0x40U) == 0U) /* Reset. */
    {
        return 0U;
    }
    delay_ms(100U);

    if ((max30102_write(0x04U, 0x00U) == 0U) ||
        (max30102_write(0x05U, 0x00U) == 0U) ||
        (max30102_write(0x06U, 0x00U) == 0U) ||
        (max30102_write(0x08U, 0x0FU) == 0U) ||
        (max30102_write(0x09U, 0x03U) == 0U) || /* SpO2 mode. */
        (max30102_write(0x0AU, 0x27U) == 0U) || /* 100 Hz, 411 us. */
        (max30102_write(0x0CU, 0x24U) == 0U) ||
        (max30102_write(0x0DU, 0x24U) == 0U))
    {
        return 0U;
    }
    return 1U;
}

static u8 read_fifo(u32 *red, u32 *ir)
{
    u8 data[6];
    u8 index;

    if ((red == 0) || (ir == 0) || (i2c_start() == 0U) ||
        (i2c_write((u8)(MAX30102_ADDR << 1)) == 0U) ||
        (i2c_write(0x07U) == 0U) || (i2c_restart() == 0U) ||
        (i2c_write((u8)((MAX30102_ADDR << 1) | 1U)) == 0U))
    {
        i2c_stop();
        return 0U;
    }

    for (index = 0U; index < 6U; ++index)
    {
        if (i2c_read((index < 5U) ? 1U : 0U, &data[index]) == 0U)
        {
            i2c_stop();
            return 0U;
        }
    }
    i2c_stop();
    *red = (((u32)data[0] << 16) | ((u32)data[1] << 8) | data[2]) & 0x3FFFFUL;
    *ir = (((u32)data[3] << 16) | ((u32)data[4] << 8) | data[5]) & 0x3FFFFUL;
    return 1U;
}

u8 finger_detected(const u32 *ir_data, int length)
{
    int index;
    u32 total = 0U;

    if ((ir_data == 0) || (length <= 0))
    {
        return 0U;
    }
    for (index = 0; index < length; ++index)
    {
        total += ir_data[index];
    }
    return ((total / (u32)length) > MAX_FINGER_IR_THRESHOLD) ? 1U : 0U;
}

u16 calculate_heart_rate(const u32 *ir_data, int length)
{
    int index;
    int last_beat = -1000;
    int beats = 0;
    int interval_sum = 0;
    int interval;
    s32 dc = 0;
    s32 ac_sum = 0;
    s32 threshold;

    if ((ir_data == 0) || (length < 5))
    {
        return 0U;
    }
    for (index = 0; index < length; ++index)
    {
        dc += (s32)ir_data[index];
    }
    dc /= length;
    for (index = 0; index < length; ++index)
    {
        s32 delta = (s32)ir_data[index] - dc;
        ac_sum += (delta < 0) ? -delta : delta;
    }
    threshold = ac_sum / length;
    if (threshold < 300)
    {
        threshold = 300;
    }
    for (index = 2; index < (length - 2); ++index)
    {
        s32 previous = (((s32)ir_data[index - 2] + (s32)ir_data[index - 1]) / 2) - dc;
        s32 current = (s32)ir_data[index] - dc;
        s32 next = (((s32)ir_data[index + 1] + (s32)ir_data[index + 2]) / 2) - dc;

        if ((current < -threshold) && (current < previous) && (current < next) &&
            ((index - last_beat) > 65))
        {
            if (last_beat > 0)
            {
                interval_sum += index - last_beat;
                ++beats;
            }
            last_beat = index;
        }
    }
    if (beats < 2)
    {
        return 0U;
    }
    interval = interval_sum / beats;
    if (interval <= 0)
    {
        return 0U;
    }
    return (u16)((60UL * 100UL) / (u32)interval);
}

u16 calculate_spo2(const u32 *red_data, const u32 *ir_data, int length)
{
    int index;
    u32 red_min;
    u32 red_max;
    u32 ir_min;
    u32 ir_max;
    u32 red_dc = 0U;
    u32 ir_dc = 0U;
    float ratio;
    float estimated;

    if ((red_data == 0) || (ir_data == 0) || (length <= 0))
    {
        return 0U;
    }
    red_min = red_max = red_data[0];
    ir_min = ir_max = ir_data[0];
    for (index = 0; index < length; ++index)
    {
        red_dc += red_data[index];
        ir_dc += ir_data[index];
        if (red_data[index] < red_min) red_min = red_data[index];
        if (red_data[index] > red_max) red_max = red_data[index];
        if (ir_data[index] < ir_min) ir_min = ir_data[index];
        if (ir_data[index] > ir_max) ir_max = ir_data[index];
    }
    red_dc /= (u32)length;
    ir_dc /= (u32)length;
    if ((red_dc == 0U) || (ir_dc == 0U) || (red_max == red_min) || (ir_max == ir_min))
    {
        return 0U;
    }
    ratio = ((float)(red_max - red_min) / (float)red_dc) /
            ((float)(ir_max - ir_min) / (float)ir_dc);
    estimated = 104.0F - (17.0F * ratio);
    if ((estimated < 70.0F) || (estimated > 100.0F))
    {
        return 0U;
    }
    return (u16)(estimated + 0.5F);
}

u8 maxsensorread(void)
{
    u16 hr;
    u16 spo2;
    u16 index;

    for (index = 0U; index < MAX_SAMPLE_COUNT; ++index)
    {
        if (read_fifo(&red_buffer[index], &ir_buffer[index]) == 0U)
        {
            stable_hr = 0U;
            stable_spo2 = 0U;
            IOCLR0 = BIT(LCD_BUZZER_PIN);
            cmdlcd(LCD_CLEAR);
            strlcd("MAX30102 I2C ERR");
            return 0U;
        }
        delay_ms(MAX_SAMPLE_PERIOD_MS);
    }

    if (finger_detected(ir_buffer, (int)MAX_SAMPLE_COUNT) == 0U)
    {
        stable_hr = 0U;
        stable_spo2 = 0U;
        IOCLR0 = BIT(LCD_BUZZER_PIN);
        cmdlcd(LCD_CLEAR);
        strlcd("Place Finger");
        return 0U;
    }

    hr = calculate_heart_rate(ir_buffer, (int)MAX_SAMPLE_COUNT);
    spo2 = calculate_spo2(red_buffer, ir_buffer, (int)MAX_SAMPLE_COUNT);
    if ((hr == 0U) || (spo2 == 0U))
    {
        stable_hr = 0U;
        stable_spo2 = 0U;
        IOCLR0 = BIT(LCD_BUZZER_PIN);
        cmdlcd(LCD_CLEAR);
        strlcd("Reading Unstable");
        return 0U;
    }

    stable_hr = hr;
    stable_spo2 = spo2;
    cmdlcd(LCD_CLEAR);
    strlcd("HR:");
    u32lcd(hr);
    strlcd(" SpO2:");
    u32lcd(spo2);
    charlcd('%');
    cmdlcd(LCD_LINE2);
    if ((hr < hr_min) || (hr > hr_max) || (spo2 < spo2_min))
    {
        strlcd("ABNORMAL");
        IOSET0 = BIT(LCD_BUZZER_PIN);
    }
    else
    {
        strlcd("Normal");
        IOCLR0 = BIT(LCD_BUZZER_PIN);
    }
    return 1U;
}
