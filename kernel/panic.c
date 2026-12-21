/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#include "../io/uart.h"
#include "../include/panic.h"

void kernel_panic(const char *reason) {
    /* Stop maskable machine interrupts before reporting a fatal condition. */
    __asm__ volatile ("csrci mstatus, 8" ::: "memory");

    uart_puts("\r\n\n*** INK KERNEL PANIC ***\r\n");
    uart_puts("Reason: ");
    uart_puts(reason != 0 ? reason : "unspecified");
    uart_puts("\r\nSystem halted.\r\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}

void kernel_assert_fail(const char *expression, const char *file, unsigned int line) {
    (void)file;
    (void)line;
    uart_puts("Assertion failed: ");
    uart_puts(expression);
    uart_puts("\r\n");
    kernel_panic("kernel assertion failure");
}
