/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#include "console.h"
#include "uart.h"

void console_write(const char *text)
{
    if (text == 0)
        return;

    uart_puts(text);
}

void console_clear(void)
{
    /* ANSI/VT100 clear-screen and home-position sequence. */
    uart_puts("\033[2J\033[H");
}

void console_set_color(console_color_t color)
{
    if (color == CONSOLE_COLOR_DEFAULT) {
        console_reset_color();
        return;
    }

    uart_puts("\033[");
    if (color == CONSOLE_COLOR_GREEN)
        uart_puts("32m");
    else if (color == CONSOLE_COLOR_CYAN)
        uart_puts("36m");
    else if (color == CONSOLE_COLOR_YELLOW)
        uart_puts("33m");
    else if (color == CONSOLE_COLOR_RED)
        uart_puts("31m");
    else
        console_reset_color();
}

void console_reset_color(void)
{
    uart_puts("\033[0m");
}

void console_print_banner(void)
{
    console_set_color(CONSOLE_COLOR_GREEN);
    uart_puts(
        "\r\n"
        "  ___       _      _  __                 \r\n"
        " |_ _|_ __ | | __ | |/ /___ _ __ _ __    \r\n"
        "  | || '_ \\| |/ / | ' // _ \\ '__| '_ \\   \r\n"
        "  | || | | |   <  | . \\  __/ |  | | | |  \r\n"
        " |___|_| |_|_|\\_\\ |_|\\_\\___|_|  |_| |_|  \r\n"
        "\r\n"
        "          R V 6 4   K E R N E L             \r\n"
        "\r\n");
    console_reset_color();
}
