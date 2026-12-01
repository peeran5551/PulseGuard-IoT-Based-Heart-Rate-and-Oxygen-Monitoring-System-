#include <stdio.h>
#include <string.h>
#include "project_pg.h"

/* Replace these values before flashing. Keep the ThingSpeak write key private. */
#define WIFI_SSID             "PEERAN"
#define WIFI_PASSWORD         "123456789"
#define THINGSPEAK_WRITE_KEY  "F4WUJ5MU2K2W8QNX"

static u8 esp_wait_for(const char *expected, u32 timeout_ms)
{
    u32 elapsed = 0U;

    while (elapsed < timeout_ms)
    {
        if (UART0_RxContains(expected) != 0U)
        {
            return 1U;
        }
        delay_ms(10U);
        elapsed += 10U;
    }
    return 0U;
}

static u8 esp_send_command(const char *command, const char *expected,
                           u32 timeout_ms)
{
    UART0_RxReset();
    UART0_Str(command);
    return esp_wait_for(expected, timeout_ms);
}

u8 esp01_connectAP(void)
{
    cmdlcd(LCD_CLEAR);
    strlcd("ESP AT Test");
    if (esp_send_command("AT\r\n", "OK", 3000U) == 0U)
    {
        cmdlcd(LCD_LINE2);
        strlcd("ESP Not Found");
        return 0U;
    }
    if ((esp_send_command("ATE0\r\n", "OK", 3000U) == 0U) ||
        (esp_send_command("AT+CIPMUX=0\r\n", "OK", 3000U) == 0U))
    {
        cmdlcd(LCD_LINE2);
        strlcd("ESP Setup Error");
        return 0U;
    }

    UART0_RxReset();
    UART0_Str("AT+CWQAP\r\n");
    delay_ms(500U);
    cmdlcd(LCD_CLEAR);
    strlcd("Connecting WiFi");
    UART0_RxReset();
    UART0_Str("AT+CWJAP=\"" WIFI_SSID "\",\"" WIFI_PASSWORD "\"\r\n");
    if ((esp_wait_for("WIFI CONNECTED", 20000U) == 0U) &&
        (UART0_RxContains("OK") == 0U))
    {
        cmdlcd(LCD_LINE2);
        strlcd("WiFi Error");
        return 0U;
    }
    cmdlcd(LCD_LINE2);
    strlcd("WiFi Ready");
    delay_ms(1000U);
    return 1U;
}

u8 esp01_sendToThingspeak(u16 hr, u16 spo2)
{
    char request[160];
    char command[24];
    u16 length;

    sprintf(request,
            "GET /update?api_key=%s&field1=%u&field2=%u HTTP/1.1\r\n"
            "Host: api.thingspeak.com\r\nConnection: close\r\n\r\n",
            THINGSPEAK_WRITE_KEY, hr, spo2);
    length = (u16)strlen(request);
    sprintf(command, "AT+CIPSEND=%u\r\n", length);

    cmdlcd(LCD_CLEAR);
    strlcd("Cloud Uploading");
    UART0_RxReset();
    UART0_Str("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80\r\n");
    if ((esp_wait_for("CONNECT", 10000U) == 0U) &&
        (UART0_RxContains("ALREADY CONNECTED") == 0U))
    {
        cmdlcd(LCD_LINE2);
        strlcd("TCP Error");
        return 0U;
    }

    if (esp_send_command(command, ">", 5000U) == 0U)
    {
        UART0_Str("AT+CIPCLOSE\r\n");
        cmdlcd(LCD_LINE2);
        strlcd("Send Prompt Err");
        return 0U;
    }

    UART0_RxReset();
    UART0_Str(request);
    if (esp_wait_for("SEND OK", 8000U) == 0U)
    {
        UART0_Str("AT+CIPCLOSE\r\n");
        cmdlcd(LCD_LINE2);
        strlcd("Send Error");
        return 0U;
    }
    if (esp_wait_for("200 OK", 10000U) != 0U)
    {
        cmdlcd(LCD_LINE2);
        strlcd("Upload OK");
    }
    else
    {
        cmdlcd(LCD_LINE2);
        strlcd("Check Channel");
    }
    UART0_RxReset();
    UART0_Str("AT+CIPCLOSE\r\n");
    return 1U;
}
