/* Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */
#ifndef INK_SMODE_PHYSMEM_H
#define INK_SMODE_PHYSMEM_H

#define SMODE_PAGE_SIZE 4096UL
#define SMODE_PHYSMEM_MAX_BYTES (1024UL * 1024UL * 1024UL)
#define SMODE_PHYSMEM_MAX_PAGES (SMODE_PHYSMEM_MAX_BYTES / SMODE_PAGE_SIZE)

typedef struct {
    unsigned long start;
    unsigned long end;
} smode_phys_range_t;

/*
 * Single-hart physical page allocator.
 * All ranges are half-open [start, end). RAM and every reservation must be
 * page-aligned by the caller. Returns 1 on success, 0 on invalid input.
 */
int smode_phys_init(unsigned long ram_start, unsigned long ram_size,
                    const smode_phys_range_t *reserved,
                    unsigned long reserved_count);
void *smode_phys_alloc_page(void);
int smode_phys_free_page(void *page);
unsigned long smode_phys_total_pages(void);
unsigned long smode_phys_free_pages(void);
int smode_phys_allocator_selftest(void);

#endif
