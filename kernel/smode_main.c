/*
 * Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 *
 * Minimal S-mode bring-up entry. Supervisor traps and timer services are
 * intentionally not enabled until their dedicated implementations are ready.
 */
#include "../io/uart.h"
#include "../include/log.h"

unsigned long smode_boot_fdt_pointer;

void smode_kmain(void)
{
    unsigned long supervisor_status;
    unsigned long translation_control;

    uart_init();

    /* These supervisor CSRs are accessible only from S-mode or higher. */
    __asm__ volatile ("csrr %0, sstatus" : "=r"(supervisor_status));
    __asm__ volatile ("csrr %0, satp" : "=r"(translation_control));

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

    log_info("S-mode boot foundation ready; trap and timer work is pending");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
