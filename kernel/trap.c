/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#include "../include/trap.h"
#include "../include/panic.h"
#include "../io/uart.h"

static unsigned long read_mcause(void) {
    unsigned long value;
    __asm__ volatile ("csrr %0, mcause" : "=r"(value));
    return value;
}

static unsigned long read_mepc(void) {
    unsigned long value;
    __asm__ volatile ("csrr %0, mepc" : "=r"(value));
    return value;
}

static unsigned long read_mtval(void) {
    unsigned long value;
    __asm__ volatile ("csrr %0, mtval" : "=r"(value));
    return value;
}

static void uart_puthex(unsigned long value) {
    static const char digits[] = "0123456789abcdef";
    int shift;

    uart_puts("0x");
    for (shift = (int)(sizeof(value) * 8) - 4; shift >= 0; shift -= 4) {
        uart_putc(digits[(value >> shift) & 0x0fUL]);
    }
}

void machine_trap_handler(const riscv_trap_frame_t *frame) {
    unsigned long cause = read_mcause();
    unsigned long pc = read_mepc();
    unsigned long value = read_mtval();
    unsigned long interrupt = cause >> (sizeof(unsigned long) * 8 - 1);
    unsigned long code = cause & ~(1UL << (sizeof(unsigned long) * 8 - 1));

    (void)frame;

    uart_puts("\r\n[TRAP] Machine-mode ");
    uart_puts(interrupt ? "interrupt" : "exception");
    uart_puts("\r\n[TRAP] mcause=");
    uart_puthex(cause);
    uart_puts(" code=");
    uart_puthex(code);
    uart_puts("\r\n[TRAP] mepc=");
    uart_puthex(pc);
    uart_puts(" mtval=");
    uart_puthex(value);
    uart_puts("\r\n");

    kernel_panic("unhandled RISC-V machine trap");
}
