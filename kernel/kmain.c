#include "../io/uart.h"
#include "../io/cli.h"

void kmain(void) {
    uart_init();
    uart_puts("\r\nInk Kernel Booted\r\n");
    cli_run();

    for (;;) {
    }
}
