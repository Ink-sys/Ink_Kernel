/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#include "cli.h"
#include "uart.h"
#include "console.h"
#include "../include/timer.h"
#include "../include/platform.h"
#include "../include/physmem.h"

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

static void print_hex(unsigned long value) {
    static const char digits[] = "0123456789abcdef";
    int shift;
    uart_puts("0x");
    for (shift = 60; shift >= 0; shift -= 4)
        uart_putc(digits[(value >> shift) & 0xFUL]);
}

static void print_prompt(void) {
    console_set_color(CONSOLE_COLOR_GREEN);
    uart_puts("<INK>");
    console_reset_color();
    uart_putc(' ');
}

static void print_help(void) {
    uart_puts("Ink Kernel commands:\r\n");
    uart_puts("  help      Show available commands\r\n");
    uart_puts("  about     Show project summary\r\n");
    uart_puts("  banner    Display the ASCII banner\r\n");
    uart_puts("  clear     Clear the terminal screen\r\n");
    uart_puts("  echo TEXT Print TEXT to the terminal\r\n");
    uart_puts("  info      Show architecture and platform\r\n");
    uart_puts("  status    Show current kernel status\r\n");
    uart_puts("  version   Show kernel version\r\n");
    uart_puts("  ticks     Show delivered machine timer interrupts\r\n");
    uart_puts("  uptime    Show uptime in seconds (QEMU timer estimate)\r\n");
    uart_puts("  meminfo   Show discovered physical memory\r\n");
    uart_puts("  memtest   Test page allocation and freeing\r\n");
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
        uart_puts("Privilege: Machine Mode (M-mode)\r\n");
        uart_puts("Console: 16550-compatible UART\r\n");
    } else if (string_equal(command, "meminfo")) {
        struct platform_memory memory;
        if (platform_get_memory(&memory)) {
            uart_puts("Physical RAM base: ");
            print_hex(memory.base);
            uart_puts("\r\nPhysical RAM size: ");
            print_unsigned(memory.size);
            uart_puts(" bytes\r\n");
            uart_puts("FDT address: ");
            print_hex(platform_fdt_address());
            uart_puts("\r\n");
        } else {
            uart_puts("Physical RAM discovery is unavailable.\r\n");
        }
    } else if (string_equal(command, "memtest")) {
        uint64 before = physmem_free_pages();
        void *first = physmem_alloc_page();
        void *second = physmem_alloc_page();
        int ok = first != (void *)0 && second != (void *)0 && first != second;
        if (first && !physmem_free_page(first)) ok = 0;
        if (second && !physmem_free_page(second)) ok = 0;
        if (physmem_free_pages() != before) ok = 0;
        uart_puts(ok ? "Page allocator smoke test: PASS\r\n" : "Page allocator smoke test: FAIL\r\n");
    } else if (string_equal(command, "about")) {
        uart_puts("Ink Kernel is an experimental 64-bit RISC-V kernel.\r\n");
        uart_puts("Current focus: kernel console and command interface.\r\n");
    } else if (string_equal(command, "status")) {
        uart_puts("Kernel status: running\r\n");
        uart_puts("Execution mode: Machine Mode (M-mode)\r\n");
        uart_puts("Timer: ");
        print_unsigned(timer_get_ticks());
        uart_puts(" ticks delivered\r\n");
    } else if (string_equal(command, "version")) {
        uart_puts("Ink Kernel version 0.1.0\r\n");
    } else if (string_equal(command, "ticks")) {
        uart_puts("Timer ticks: ");
        print_unsigned(timer_get_ticks());
        uart_puts("\r\n");
    } else if (string_equal(command, "uptime")) {
        uart_puts("Uptime estimate: ");
        print_unsigned(timer_get_ticks());
        uart_puts(" seconds\r\n");
        uart_puts("(Based on the current QEMU virt 10 MHz timer configuration.)\r\n");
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
    int overflow = 0;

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
            if (overflow) {
                uart_puts("Error: command exceeds 127 characters; input discarded.\r\n");
            } else {
                buffer[length] = '\0';
                execute_command(buffer);
            }
            length = 0;
            overflow = 0;
            skip_lf = (c == '\r');
            print_prompt();
        } else if (c == '\b' || c == 0x7f) {
            if (overflow) {
                /* Keep discarding until Enter so a truncated command never runs. */
            } else if (length > 0) {
                length--;
                uart_puts("\b \b");
            }
        } else if (c >= 32 && c <= 126) {
            if (length < CLI_BUFFER_SIZE - 1 && !overflow) {
                buffer[length++] = c;
                uart_putc(c);
            } else if (!overflow) {
                overflow = 1;
                uart_puts("\r\nInput limit reached; command will be discarded.\r\n");
            }
        }
    }
}
