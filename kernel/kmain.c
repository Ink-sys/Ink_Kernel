#include "../io/uart.h"
#include "../io/cli.h"
#include "../include/log.h"
#include "../include/panic.h"

void kmain(void) {
    uart_init();

    log_info("Ink Kernel booted");
    log_info("Architecture: RISC-V 64-bit");
    log_info("Platform: QEMU virt");
    KASSERT(1 == 1);
    log_info("Kernel assertions: online");

    cli_run();

    kernel_panic("CLI returned unexpectedly");
}
