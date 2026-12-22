/*
 * Machine-mode trap dispatch.
 * Timer interrupts are serviced and returned from; unexpected traps panic.
 */
#include "../include/trap.h"
#include "../include/panic.h"
#include "../io/uart.h"
#include "../include/timer.h"

#define MCAUSE_INTERRUPT_BIT (1UL << 63)
#define MCAUSE_CODE_MASK     (~MCAUSE_INTERRUPT_BIT)
#define MACHINE_TIMER_CAUSE  7UL

static unsigned long read_mcause(void)
{
    unsigned long value;
    __asm__ volatile ("csrr %0, mcause" : "=r"(value));
    return value;
}

static unsigned long read_mepc(void)
{
    unsigned long value;
    __asm__ volatile ("csrr %0, mepc" : "=r"(value));
    return value;
}

static unsigned long read_mtval(void)
{
    unsigned long value;
    __asm__ volatile ("csrr %0, mtval" : "=r"(value));
    return value;
}

static void uart_puthex(unsigned long value)
{
    static const char digits[] = "0123456789abcdef";
    int shift;

    uart_puts("0x");
    for (shift = 60; shift >= 0; shift -= 4)
        uart_putc(digits[(value >> shift) & 0x0fUL]);
}

void machine_trap_handler(riscv_trap_frame_t *frame)
{
    unsigned long cause = read_mcause();
    unsigned long is_interrupt = (cause & MCAUSE_INTERRUPT_BIT) != 0;
    unsigned long code = cause & MCAUSE_CODE_MASK;

    (void)frame;

    if (is_interrupt && code == MACHINE_TIMER_CAUSE) {
        timer_handle_interrupt();
        return;
    }

    uart_puts("\r\n[TRAP] Unhandled machine trap\r\nmcause=");
    uart_puthex(cause);
    uart_puts("\r\nmepc=");
    uart_puthex(read_mepc());
    uart_puts("\r\nmtval=");
    uart_puthex(read_mtval());
    uart_puts("\r\n");

    kernel_panic("unhandled RISC-V machine trap");
}
