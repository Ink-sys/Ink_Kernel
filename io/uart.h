/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#ifndef UART_H
#define UART_H

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *str);
char uart_getc(void);
int uart_try_getc(char *c);
int uart_rx_ready(void);
int uart_tx_ready(void);

#endif
