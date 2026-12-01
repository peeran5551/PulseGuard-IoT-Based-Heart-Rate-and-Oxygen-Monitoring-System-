#include <LPC21xx.h>
#include "project_pg.h"

static volatile u8 rx_buffer[UART_RX_BUFFER_SIZE];
static volatile u8 rx_count = 0U;
static volatile u8 rx_overflow = 0U;

static void uart0_store_rx(u8 value)
{
    if (rx_count < (UART_RX_BUFFER_SIZE - 1U))
    {
        rx_buffer[rx_count++] = value;
        rx_buffer[rx_count] = 0U;
    }
    else
    {
        rx_overflow = 1U;
    }
}

void UART0_isr(void) __irq
{
    u8 interrupt_id;

    while ((U0IIR & 0x01U) == 0U)
    {
        interrupt_id = (u8)(U0IIR & 0x0EU);
        if ((interrupt_id == 0x04U) || (interrupt_id == 0x0CU))
        {
            while ((U0LSR & 0x01U) != 0U)
            {
                uart0_store_rx((u8)U0RBR);
            }
        }
        else if (interrupt_id == 0x06U)
        {
            (void)U0LSR;           /* Clear receiver-line-status IRQ. */
        }
        else
        {
            break;
        }
    }
    VICVectAddr = 0U;
}

void InitUART0(void)
{
    PINSEL0 = (PINSEL0 & ~UART0_PINSEL_MASK) | UART0_PINSEL_VALUE;

    U0LCR = 0x83U;                 /* 8-N-1, DLAB=1. */
    U0DLL = (u8)(UART0_DIVISOR & 0xFFU);
    U0DLM = (u8)(UART0_DIVISOR >> 8);
    //U0FDR = 0x10U;                 /* MulVal=1, DivAddVal=0. */
    U0LCR = 0x03U;                 /* DLAB=0. */
    U0FCR = 0x07U;                 /* FIFO enabled; clear RX and TX FIFOs. */

    UART0_RxReset();
    VICIntSelect &= ~BIT(6);
    VICVectAddr0 = (u32)UART0_isr;
    VICVectCntl0 = 0x20U | 6U;
    VICIntEnable |= BIT(6);
    U0IER = 0x01U;                 /* RX data only: never enable THRE IRQ. */
}

void UART0_Tx(u8 value)
{
    while ((U0LSR & 0x20U) == 0U)
    {
    }
    U0THR = value;
}

void UART0_Str(const char *text)
{
    if (text == 0)
    {
        return;
    }
    while (*text != '\0')
    {
        UART0_Tx((u8)*text++);
    }
}

void UART0_RxReset(void)
{
    u8 ier = (u8)U0IER;

    U0IER = (u8)(ier & ~0x01U);
    rx_count = 0U;
    rx_overflow = 0U;
    rx_buffer[0] = 0U;
    U0FCR = 0x07U;
    U0IER = ier;
}

u8 UART0_RxContains(const char *text)
{
    u8 start;
    u8 matched;
    u8 available;

    if ((text == 0) || (*text == '\0') || (rx_overflow != 0U))
    {
        return 0U;
    }

    available = rx_count;
    for (start = 0U; start < available; ++start)
    {
        matched = 0U;
        while ((text[matched] != '\0') && ((u8)(start + matched) < available) &&
               (rx_buffer[start + matched] == (u8)text[matched]))
        {
            ++matched;
        }
        if (text[matched] == '\0')
        {
            return 1U;
        }
    }
    return 0U;
}
