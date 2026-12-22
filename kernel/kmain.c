/*
 * Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */
#include "../io/uart.h"
#include "../io/cli.h"
#include "../include/log.h"
#include "../include/panic.h"
#include "../include/timer.h"

void kmain(void)
{
    unsigned long trap_vector;

    uart_init();

    __asm__ volatile ("csrr %0, mtvec" : "=r"(trap_vector));
    log_info("Ink Kernel booted");
    log_info("Architecture: RISC-V 64-bit");
    log_info("Platform: QEMU virt");
    KASSERT(1 == 1);
    log_info("Kernel assertions: online");

    if ((trap_vector & 3UL) != 0)
        kernel_panic("invalid machine trap-vector mode");

    log_info("Machine-mode trap vector: installed");
    timer_init();
    log_info("Machine timer: enabled");

    cli_run();
    kernel_panic("CLI returned unexpectedly");
}
