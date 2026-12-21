/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#ifndef INK_ERROR_H
#define INK_ERROR_H

typedef enum {
    INK_OK = 0,
    INK_ERR_INVALID_ARGUMENT = -1,
    INK_ERR_OUT_OF_MEMORY = -2,
    INK_ERR_NOT_FOUND = -3,
    INK_ERR_NOT_READY = -4,
    INK_ERR_UNSUPPORTED = -5,
    INK_ERR_IO = -6,
    INK_ERR_CORRUPT = -7
} ink_error_t;

#endif
