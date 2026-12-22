/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#ifndef INK_CONSOLE_H
#define INK_CONSOLE_H

/* Text console helpers layered on the polling UART driver. */
typedef enum {
    CONSOLE_COLOR_DEFAULT = 0,
    CONSOLE_COLOR_GREEN = 32,
    CONSOLE_COLOR_CYAN = 36,
    CONSOLE_COLOR_YELLOW = 33,
    CONSOLE_COLOR_RED = 31
} console_color_t;

void console_write(const char *text);
void console_clear(void);
void console_set_color(console_color_t color);
void console_reset_color(void);
void console_print_banner(void);

#endif
