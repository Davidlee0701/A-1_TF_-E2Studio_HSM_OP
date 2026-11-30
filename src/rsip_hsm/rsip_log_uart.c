/*******************************************************************************
* File Name   : rsip_log_uart.c
* Device(s)   : R-Car U5L4 Host CPU (CPU0)
* Description : Minimal polling UART log on RLIN3_1 (115200 8N1).
*
*   GHS original : PE0/macro/simple_uart/Debug_UART.c + UART.c + UARTIO.c
*                  UART_init_debug(PORT_0,BIT_5,ALTERN1, PORT_0,BIT_4,ALTERN1, RLIN3_1)
*                  -> CKS_RLINC = CLK_P080, MSR_RLIN3 = 0, register sequence
*                     LWBR/LBRP01/LEDE/LBFC/LSC/LUOR1/LMD/LCUC/LUOER (TX safe mode)
*   e2 studio    : the same RLIN3 register sequence (identical offsets), but
*                  - clock source/frequency come from the FSP clock tab
*                    (BSP_CFG_CLOCK_RLIN3_HZ, default Main OSC 20 MHz)
*                  - module standby / guard are released by R_BSP_WarmStart()
*                    (R_BSP_ModuleStandbyEnableAll / R_BSP_GuardEnableAccessAll);
*                    MSR_RLIN3 is cleared here again like the GHS code does
*                  - pins by R_IOPORT_PinCfg() (P00_5 ALT-OUT1, P00_4 ALT-IN1)
*                  - printf is a small self-contained formatter (no heap / no
*                    newlib vsnprintf, so BSP heap size 0 is fine)
*
*   144PIN-PB : P00_5 TXD / P00_4 RXD go to the on-board J-Link VCOM when J16 is
*               closed (UM R20UT5643 5.1). Open the "JLink CDC UART Port" COMx.
* History     : 30.11.2026 1.00  e2 studio / FSP 1.3.0+RSIP migration
*******************************************************************************/
#include <stdarg.h>
#include "hal_data.h"
#include "rsip_hsm_cfg.h"
#include "rsip_log_uart.h"

#define SFR08(a)          (*(volatile uint8_t  *)(uintptr_t)(a))
#define SFR16(a)          (*(volatile uint16_t *)(uintptr_t)(a))
#define RLN_BASE          (RSIP_CFG_LOG_RLIN3_BASE)

/* same offsets as GHS UART.c */
#define RLN3nLWBR         SFR08(RLN_BASE + 0x01u)   /* baud rate select           */
#define RLN3nLBRP01       SFR16(RLN_BASE + 0x02u)   /* baud rate prescaler        */
#define RLN3nLMD          SFR08(RLN_BASE + 0x08u)   /* mode                        */
#define RLN3nLBFC         SFR08(RLN_BASE + 0x09u)   /* UART configuration          */
#define RLN3nLSC          SFR08(RLN_BASE + 0x0Au)   /* space configuration         */
#define RLN3nLEDE         SFR08(RLN_BASE + 0x0Du)   /* error detection enable      */
#define RLN3nLCUC         SFR08(RLN_BASE + 0x0Eu)   /* control                     */
#define RLN3nLMST         SFR08(RLN_BASE + 0x11u)   /* mode status                 */
#define RLN3nLST          SFR08(RLN_BASE + 0x12u)   /* status (bit4 = transmitting)*/
#define RLN3nLUOER        SFR08(RLN_BASE + 0x20u)   /* operation enable            */
#define RLN3nLUOR1        SFR08(RLN_BASE + 0x21u)   /* option 1                    */
#define RLN3nLUTDR        SFR08(RLN_BASE + 0x24u)   /* transmit data               */

/* module standby (same raw addresses as GHS UART.c) */
#define RSIP_MSRKCPROT    (*(volatile uint32_t *)0x5C081710u)
#define RSIP_MSR_RLIN3    (*(volatile uint32_t *)0x5C081060u)
#define RSIP_KCPROT_UNLOCK (0xA5A5A501u)
#define RSIP_KCPROT_LOCK   (0xA5A5A500u)

static volatile uint32_t s_log_ready;
volatile uint32_t g_rsip_log_init_err;     /* 0 = OK */

uint32_t rsip_log_init(uint32_t baud)
{
    const uint32_t basefreq = BSP_CFG_CLOCK_RLIN3_HZ;
    uint32_t prs = 0u;
    uint32_t brs;
    uint32_t real;
    uint32_t guard;

    s_log_ready = 0u;
    g_rsip_log_init_err = 0u;

    /* GHS formula: 16 samples per bit, prescaler 2^prs */
    brs = (basefreq + (baud << 3)) / (baud << 4);
    while (brs > 0x00010000u)
    {
        brs >>= 1;
        prs++;
    }
    if ((brs == 0u) || (prs > 7u))
    {
        g_rsip_log_init_err = 1u;
        return 1u;
    }
    real = (basefreq >> (prs + 4u)) / brs;
    if ((real > ((baud * 102u) / 100u)) || (real < ((baud * 98u) / 100u)))
    {
        g_rsip_log_init_err = 1u;        /* > 2 % error : change RLIN3 clock in FSP Clocks tab */
        return 1u;
    }
    brs--;

    /* RLIN3 clock supply (GHS: MSR_RLIN3 = 0) */
    if (RSIP_MSR_RLIN3 != 0u)
    {
        RSIP_MSRKCPROT = RSIP_KCPROT_UNLOCK;
        RSIP_MSR_RLIN3 = 0u;
        RSIP_MSRKCPROT = RSIP_KCPROT_LOCK;
    }

    /* pins : GHS PORT_Enable(PORT_0, BIT_5, OUTPUT, ALTERN1) / (PORT_0, BIT_4, INPUT, ALTERN1) */
    (void) R_IOPORT_PinCfg(&IOPORT_CFG_CTRL, RSIP_CFG_LOG_TX_PIN,
                           (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PORT_DIRECTION_OUTPUT);
    (void) R_IOPORT_PinCfg(&IOPORT_CFG_CTRL, RSIP_CFG_LOG_RX_PIN,
                           (uint32_t) IOPORT_CFG_PERIPHERAL_PIN | (uint32_t) IOPORT_CFG_PORT_DIRECTION_INPUT);

    /* register sequence = GHS UARTInit() (TX safe mode, 8N1, LSB first) */
    RLN3nLWBR   = (uint8_t) (prs << 1);
    RLN3nLBRP01 = (uint16_t) brs;
    RLN3nLEDE   = 0x0Cu;                 /* framing / overrun error detection   */
    RLN3nLBFC   = 0x00u;                 /* 8 bit, no parity, 1 stop, LSB first */
    RLN3nLSC    = 0x00u;
    RLN3nLUOR1  = 0x08u;                 /* TX interrupt at end of transmission */
    RLN3nLMD    = 0x21u;                 /* UART mode, noise filter disabled    */
    RLN3nLCUC   = 0x01u;                 /* leave reset mode                    */
    guard = 1000000u;
    while ((RLN3nLMST & 0x01u) == 0u)
    {
        if (--guard == 0u)
        {
            g_rsip_log_init_err = 2u;    /* RLIN31 did not leave reset : clock / standby */
            return 2u;
        }
    }
    RLN3nLUOER = 0x03u;                  /* TX + RX enable */

    s_log_ready = 1u;
    return 0u;
}

void rsip_log_putc(char c)
{
    uint32_t guard = 200000u;

    if (s_log_ready == 0u)
    {
        return;
    }
    while (((RLN3nLST & 0x10u) != 0u) && (guard > 0u))
    {
        guard--;
    }
    RLN3nLUTDR = (uint8_t) c;
    guard = 200000u;
    while (((RLN3nLST & 0x10u) != 0u) && (guard > 0u))
    {
        guard--;
    }
}

void rsip_log_puts(const char *s)
{
    while (*s != '\0')
    {
        rsip_log_putc(*s);
        s++;
    }
}

static int put_num(uint32_t v, uint32_t base, uint32_t upper, int width, char pad, int left, int neg)
{
    char buf[12];
    int  n = 0;
    int  len;
    int  out = 0;
    const char *dig = (upper != 0u) ? "0123456789ABCDEF" : "0123456789abcdef";

    do
    {
        buf[n++] = dig[v % base];
        v /= base;
    } while ((v != 0u) && (n < (int) sizeof(buf)));

    len = n + ((neg != 0) ? 1 : 0);
    if ((neg != 0) && (pad == '0'))
    {
        rsip_log_putc('-');
        out++;
    }
    if (left == 0)
    {
        while (len < width)
        {
            rsip_log_putc(pad);
            out++;
            width--;
        }
    }
    if ((neg != 0) && (pad != '0'))
    {
        rsip_log_putc('-');
        out++;
    }
    while (n > 0)
    {
        rsip_log_putc(buf[--n]);
        out++;
    }
    if (left != 0)
    {
        while (len < width)
        {
            rsip_log_putc(' ');
            out++;
            width--;
        }
    }
    return out;
}

int rsip_log_printf(const char *fmt, ...)
{
    va_list ap;
    int     out = 0;

    va_start(ap, fmt);
    while (*fmt != '\0')
    {
        char pad   = ' ';
        int  width = 0;
        int  left  = 0;

        if (*fmt != '%')
        {
            rsip_log_putc(*fmt++);           /* GHS log strings already use "\r\n" */
            out++;
            continue;
        }
        fmt++;
        if (*fmt == '-')
        {
            left = 1;
            fmt++;
        }
        if (*fmt == '0')
        {
            pad = '0';
            fmt++;
        }
        while ((*fmt >= '0') && (*fmt <= '9'))
        {
            width = (width * 10) + (*fmt - '0');
            fmt++;
        }
        while (*fmt == 'l')
        {
            fmt++;
        }
        switch (*fmt)
        {
            case 's':
            {
                const char *s = va_arg(ap, const char *);
                int l = 0;
                if (s == NULL)
                {
                    s = "(null)";
                }
                while (s[l] != '\0')
                {
                    l++;
                }
                if (left == 0)
                {
                    for (; l < width; width--)
                    {
                        rsip_log_putc(' ');
                        out++;
                    }
                }
                rsip_log_puts(s);
                out += l;
                if (left != 0)
                {
                    for (; l < width; width--)
                    {
                        rsip_log_putc(' ');
                        out++;
                    }
                }
                break;
            }
            case 'c':
                rsip_log_putc((char) va_arg(ap, int));
                out++;
                break;
            case 'd':
            case 'i':
            {
                int32_t v = (int32_t) va_arg(ap, int);
                out += put_num((v < 0) ? (uint32_t) (-v) : (uint32_t) v, 10u, 0u, width, pad, left, (v < 0) ? 1 : 0);
                break;
            }
            case 'u':
                out += put_num((uint32_t) va_arg(ap, unsigned int), 10u, 0u, width, pad, left, 0);
                break;
            case 'x':
                out += put_num((uint32_t) va_arg(ap, unsigned int), 16u, 0u, width, pad, left, 0);
                break;
            case 'X':
                out += put_num((uint32_t) va_arg(ap, unsigned int), 16u, 1u, width, pad, left, 0);
                break;
            case 'p':
                rsip_log_puts("0x");
                out += 2 + put_num((uint32_t) (uintptr_t) va_arg(ap, void *), 16u, 0u, 8, '0', 0, 0);
                break;
            case '%':
                rsip_log_putc('%');
                out++;
                break;
            case '\0':
                fmt--;                   /* stray '%' at end of string */
                break;
            default:
                rsip_log_putc('%');
                rsip_log_putc(*fmt);
                out += 2;
                break;
        }
        fmt++;
    }
    va_end(ap);
    return out;
}
