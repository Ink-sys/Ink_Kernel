/*
 * Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 *
 * Minimal S-mode bring-up entry with delegated breakpoint and register tests.
 */
#include "../io/uart.h"
#include "../include/log.h"
#include "../include/smode_trap.h"

unsigned long smode_boot_fdt_pointer;
static volatile unsigned long smode_breakpoint_count;
volatile unsigned long smode_trap_debug_sp;
volatile unsigned long smode_trap_debug_gp;
volatile unsigned long smode_trap_debug_scause;

static void smode_log_hex(const char *label, unsigned long value)
{
    static const char digits[] = "0123456789abcdef";
    char buffer[17];
    unsigned int i;

    for (i = 0; i < 16; ++i) {
        buffer[15U - i] = digits[value & 0xFUL];
        value >>= 4;
    }
    buffer[16] = 0;
    uart_puts(label);
    uart_puts(buffer);
    uart_putc('\\r');
    uart_putc('\\n');
}

int smode_register_results_check(const unsigned long *registers,
                                 unsigned long expected_sp)
{
    unsigned int reg;

    if (registers[0] != 0 || registers[2] != expected_sp)
        return 0;

    for (reg = 1; reg < 32; ++reg) {
        if (reg == 2)
            continue;
        if (registers[reg] != (0x100UL + reg))
            return 0;
    }
    return 1;
}

void smode_trap_handler(smode_trap_frame_t *frame)
{
    /*
     * OpenSBI delegates breakpoint exceptions (cause 3) to S-mode on
     * QEMU virt. Decode the instruction length (compressed or 32-bit).
     */
    if (frame->scause == 3UL) {
        const volatile unsigned short *instruction =
            (const volatile unsigned short *)frame->sepc;
        frame->sepc += ((*instruction & 3U) == 3U) ? 4UL : 2UL;
        smode_breakpoint_count++;
        return;
    }

    log_error("Unhandled S-mode trap; kernel halted");
    smode_log_hex("scause=0x", frame->scause);
    smode_log_hex("sepc=0x", frame->sepc);
    smode_log_hex("stval=0x", frame->stval);
    smode_log_hex("raw_sp=0x", smode_trap_debug_sp);
    smode_log_hex("raw_gp=0x", smode_trap_debug_gp);
    smode_log_hex("raw_scause=0x", smode_trap_debug_scause);
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

void smode_kmain(void)
{
    unsigned long supervisor_status;
    unsigned long translation_control;
    unsigned long vector_address = (unsigned long)&smode_trap_vector;
    int registers_ok;

    uart_init();

    __asm__ volatile ("csrr %0, sstatus" : "=r"(supervisor_status));
    __asm__ volatile ("csrr %0, satp" : "=r"(translation_control));
    __asm__ volatile ("csrw stvec, %0" :: "r"(vector_address) : "memory");
    __asm__ volatile ("csrw sie, zero" ::: "memory");
    __asm__ volatile ("csrci sstatus, 2" ::: "memory");

    log_info("Ink S-mode kernel entered");
    log_info("Supervisor privilege confirmed");
    log_info("Initial address translation mode: bare");

    if (translation_control != 0)
        log_warn("Unexpected active address translation at kernel entry");

    if ((supervisor_status & (1UL << 1)) != 0)
        log_warn("Supervisor interrupts were enabled at kernel entry");
    else
        log_info("Supervisor interrupts are disabled at kernel entry");

    if (smode_boot_fdt_pointer != 0)
        log_info("OpenSBI FDT hand-off received");
    else
        log_warn("OpenSBI FDT pointer is null");

    registers_ok = smode_register_preservation_test();
    if (registers_ok && smode_breakpoint_count == 1)
        log_info("S-mode integer register preservation test: PASS");
    else
        log_error("S-mode integer register preservation test: FAIL");

    log_info("S-mode SBI timer integration is pending");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
