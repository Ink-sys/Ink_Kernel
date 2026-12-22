/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */
#ifndef INK_PHYSMEM_H
#define INK_PHYSMEM_H
#include "types.h"
int physmem_init(void);
void *physmem_alloc_page(void);
int physmem_free_page(void *page);
uint64 physmem_total_pages(void);
uint64 physmem_free_pages(void);
#endif
