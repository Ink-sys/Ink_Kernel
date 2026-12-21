/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#ifndef INK_PANIC_H
#define INK_PANIC_H

void kernel_panic(const char *reason);
void kernel_assert_fail(const char *expression, const char *file, unsigned int line);

#define KASSERT(expression) \
    do { \
        if (!(expression)) { \
            kernel_assert_fail(#expression, __FILE__, (unsigned int)__LINE__); \
        } \
    } while (0)

#endif
