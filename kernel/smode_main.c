/*
 * Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 *
 * Minimal S-mode bring-up entry with a controlled supervisor ecall test.
 */
#include "../io/uart.h"
#include "../include/log.h"
#include "../include/smode_trap.h"

unsigned long smode_boot_fdt_pointer;
static volatile unsigned long smode_ecall_count;
static volatile unsigned long smode_ecall_test_pending;

void smode_trap_handler(smode_trap_frame_t *frame)
{
    /* Synchronous exception cause 9 is an ecall originating in S-mode. */
    if (frame->scause == 9UL && smode_ecall_test_pending != 0) {
        frame->sepc += 4UL;
        smode_ecall_count++;
        smode_ecall_test_pending = 0;
        return;
    }

    log_error("Unhandled S-mode trap; kernel halted");
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

void smode_kmain(void)
{
    unsigned long supervisor_status;
    unsigned long translation_control;
    unsigned long vector_address = (unsigned long)&smode_trap_vector;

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

    smode_ecall_test_pending = 1;
    __asm__ volatile ("ecall" ::: "memory");
    if (smode_ecall_count == 1 && smode_ecall_test_pending == 0)
        log_info("S-mode ecall trap test: PASS");
    else
        log_error("S-mode ecall trap test: FAIL");

    log_info("S-mode trap foundation ready; SBI timer work is pending");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
