/*******************************************************************************
* File Name   : rsip_log_uart.h
* Device(s)   : R-Car U5L4 Host CPU (CPU0)
* Description : Minimal polling UART log on RLIN3_1 for the RSIP test.
*               Replaces GHS PE0/macro/simple_uart (UART_init_debug + printf).
* History     : 30.11.2026 1.00  e2 studio / FSP 1.3.0+RSIP migration
*******************************************************************************/
#ifndef RSIP_LOG_UART_H
#define RSIP_LOG_UART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* returns 0 = OK, 1 = baud rate not reachable with BSP_CFG_CLOCK_RLIN3_HZ */
uint32_t rsip_log_init(uint32_t baud);
void     rsip_log_putc(char c);
void     rsip_log_puts(const char *s);

/* printf subset : %s %c %d %u %x %X %p %%, flags '0' '-', width, 'l' ignored */
int      rsip_log_printf(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif /* RSIP_LOG_UART_H */
