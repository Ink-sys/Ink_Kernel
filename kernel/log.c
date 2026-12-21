/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#include "../io/uart.h"
#include "../include/log.h"

static void log_message(const char *level, const char *message) {
    uart_puts("[");
    uart_puts(level);
    uart_puts("] ");
    uart_puts(message);
    uart_puts("\r\n");
}

void log_info(const char *message) {
    log_message("INFO", message);
}

void log_warn(const char *message) {
    log_message("WARN", message);
}

void log_error(const char *message) {
    log_message("ERROR", message);
}
