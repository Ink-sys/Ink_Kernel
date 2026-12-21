/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#include "uart.h"

#define UART0_BASE 0x10000000UL

#define UART_RBR 0
#define UART_THR 0
#define UART_IER 1
#define UART_FCR 2
#define UART_LCR 3
#define UART_MCR 4
#define UART_LSR 5

#define UART_LSR_DATA_READY 0x01
#define UART_LSR_THR_EMPTY  0x20

static volatile unsigned char * const uart =
    (volatile unsigned char *)UART0_BASE;

void uart_init(void) {
    uart[UART_IER] = 0x00;
    uart[UART_LCR] = 0x80;
    uart[UART_THR] = 0x01;
    uart[UART_IER] = 0x00;
    uart[UART_LCR] = 0x03;
    uart[UART_FCR] = 0x07;
    uart[UART_MCR] = 0x03;
}

int uart_rx_ready(void) {
    return (uart[UART_LSR] & UART_LSR_DATA_READY) != 0;
}

int uart_tx_ready(void) {
    return (uart[UART_LSR] & UART_LSR_THR_EMPTY) != 0;
}

void uart_putc(char c) {
    while (!uart_tx_ready()) {
    }
    uart[UART_THR] = (unsigned char)c;
}

void uart_puts(const char *str) {
    while (*str != '\0') {
        uart_putc(*str++);
    }
}

int uart_try_getc(char *c) {
    if (!uart_rx_ready()) {
        return 0;
    }
    *c = (char)uart[UART_RBR];
    return 1;
}

char uart_getc(void) {
    char c;
    while (!uart_try_getc(&c)) {
    }
    return c;
}
