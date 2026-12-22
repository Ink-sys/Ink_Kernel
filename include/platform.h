/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#ifndef INK_PLATFORM_H
#define INK_PLATFORM_H

#include "types.h"

struct platform_memory {
    uint64 base;
    uint64 size;
};

extern uint64 boot_fdt_pointer;

int platform_init(uint64 fdt_address);
int platform_get_memory(struct platform_memory *memory);
uint64 platform_fdt_address(void);
uint64 platform_fdt_size(void);

#endif
