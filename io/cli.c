/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#include "cli.h"
#include "uart.h"
#include "console.h"
#include "../include/timer.h"

#define CLI_BUFFER_SIZE 128

static int string_equal(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        if (*a != *b) return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static int starts_with(const char *text, const char *prefix) {
    while (*prefix != '\0') {
        if (*text != *prefix) return 0;
        text++;
        prefix++;
    }
    return 1;
}

static void print_unsigned(unsigned long value) {
    char digits[20];
    unsigned int count = 0;

    if (value == 0) {
        uart_putc('0');
        return;
    }

    while (value != 0 && count < sizeof(digits)) {
        digits[count++] = (char)('0' + (value % 10UL));
        value /= 10UL;
    }

    while (count > 0)
        uart_putc(digits[--count]);
}

static void print_prompt(void) {
    uart_puts("ink> ");
}

static void print_help(void) {
    uart_puts("Available commands:\r\n");
    uart_puts("  help     Show this help message\r\n");
    uart_puts("  banner   Display the Ink ASCII banner\r\n");
    uart_puts("  clear    Clear the terminal screen\r\n");
    uart_puts("  echo     Print text to the terminal\r\n");
    uart_puts("  info     Show kernel information\r\n");
    uart_puts("  version  Show kernel version\r\n");
    uart_puts("  ticks    Show delivered machine timer interrupts\r\n");
}

static void execute_command(const char *command) {
    while (*command == ' ') command++;
    if (*command == '\0') return;

    if (string_equal(command, "help")) {
        print_help();
    } else if (string_equal(command, "banner")) {
        console_print_banner();
    } else if (string_equal(command, "clear")) {
        console_clear();
    } else if (string_equal(command, "echo")) {
        uart_puts("\r\n");
    } else if (starts_with(command, "echo ")) {
        uart_puts(command + 5);
        uart_puts("\r\n");
    } else if (string_equal(command, "info")) {
        uart_puts("Ink Kernel\r\n");
        uart_puts("Architecture: RISC-V 64-bit\r\n");
        uart_puts("Platform: QEMU virt\r\n");
        uart_puts("Console: 16550 UART + ANSI text helpers\r\n");
    } else if (string_equal(command, "version")) {
        uart_puts("Ink Kernel version 0.1.0\r\n");
    } else if (string_equal(command, "ticks")) {
        uart_puts("Timer ticks: ");
        print_unsigned(timer_get_ticks());
        uart_puts("\r\n");
    } else {
        uart_puts("Unknown command: ");
        uart_puts(command);
        uart_puts("\r\nType 'help' to see available commands.\r\n");
    }
}

void cli_run(void) {
    char buffer[CLI_BUFFER_SIZE];
    unsigned int length = 0;
    int skip_lf = 0;

    console_print_banner();
    uart_puts("Ink Kernel CLI\r\n");
    uart_puts("Type 'help' to see available commands.\r\n");
    print_prompt();

    for (;;) {
        char c = uart_getc();

        if (skip_lf) {
            skip_lf = 0;
            if (c == '\n') continue;
        }

        if (c == '\r' || c == '\n') {
            uart_puts("\r\n");
            buffer[length] = '\0';
            execute_command(buffer);
            length = 0;
            skip_lf = (c == '\r');
            print_prompt();
        } else if (c == '\b' || c == 0x7f) {
            if (length > 0) {
                length--;
                uart_puts("\b \b");
            }
        } else if (c >= 32 && c <= 126) {
            if (length < CLI_BUFFER_SIZE - 1) {
                buffer[length++] = c;
                uart_putc(c);
            }
        }
    }
}
