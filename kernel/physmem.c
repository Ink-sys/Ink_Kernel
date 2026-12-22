/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */
#include "../include/physmem.h"
#include "../include/platform.h"
#define PAGE_SIZE 4096UL
#define MAX_MANAGED_BYTES (1024UL * 1024UL * 1024UL)
#define MAX_PAGES (MAX_MANAGED_BYTES / PAGE_SIZE)
#define BITMAP_BYTES (MAX_PAGES / 8UL)
extern char _kernel_end;
static uint8 page_bitmap[BITMAP_BYTES];
static uint64 managed_base, managed_pages, available_pages;
static int allocator_ready;
static int page_is_used(uint64 i) { return (page_bitmap[i >> 3] & (uint8)(1U << (i & 7U))) != 0; }
static void mark_page(uint64 i, int used) {
    uint8 mask = (uint8)(1U << (i & 7U));
    if (used) page_bitmap[i >> 3] |= mask;
    else page_bitmap[i >> 3] &= (uint8)~mask;
}
static void reserve_range(uint64 start, uint64 size) {
    uint64 end, first, last, i, limit = managed_base + managed_pages * PAGE_SIZE;
    if (!size || start > (uint64)-1 - size) return;
    end = start + size;
    if (end <= managed_base || start >= limit) return;
    first = start <= managed_base ? 0 : (start - managed_base) / PAGE_SIZE;
    last = end >= limit ? managed_pages : (end - managed_base + PAGE_SIZE - 1UL) / PAGE_SIZE;
    if (last > managed_pages) last = managed_pages;
    for (i = first; i < last; ++i) if (!page_is_used(i)) { mark_page(i, 1); --available_pages; }
}
int physmem_init(void) {
    struct platform_memory memory;
    uint64 aligned, offset, usable, i, fdt, fdt_size, kernel_end;
    allocator_ready = 0; managed_base = managed_pages = available_pages = 0;
    for (i = 0; i < BITMAP_BYTES; ++i) page_bitmap[i] = 0xffU;
    if (!platform_get_memory(&memory) || !memory.size || memory.base > (uint64)-1 - (PAGE_SIZE - 1UL)) return 0;
    aligned = (memory.base + PAGE_SIZE - 1UL) & ~(PAGE_SIZE - 1UL);
    offset = aligned - memory.base;
    if (offset >= memory.size) return 0;
    usable = memory.size - offset;
    if (usable > MAX_MANAGED_BYTES) usable = MAX_MANAGED_BYTES;
    managed_pages = usable / PAGE_SIZE;
    if (!managed_pages) return 0;
    managed_base = aligned;
    for (i = 0; i < managed_pages; ++i) { mark_page(i, 0); ++available_pages; }
    kernel_end = (uint64)&_kernel_end;
    if (kernel_end < managed_base) return 0;
    reserve_range(managed_base, kernel_end - managed_base);
    fdt = platform_fdt_address(); fdt_size = platform_fdt_size();
    if (!fdt || !fdt_size) return 0;
    reserve_range(fdt, fdt_size);
    allocator_ready = 1;
    return 1;
}
void *physmem_alloc_page(void) {
    uint64 i;
    if (!allocator_ready || !available_pages) return (void *)0;
    for (i = 0; i < managed_pages; ++i) if (!page_is_used(i)) {
        mark_page(i, 1); --available_pages;
        return (void *)(managed_base + i * PAGE_SIZE);
    }
    return (void *)0;
}
int physmem_free_page(void *page) {
    uint64 a = (uint64)page, i, fdt, fdt_size;
    if (!allocator_ready || !page || (a & (PAGE_SIZE - 1UL)) || a < managed_base ||
        a >= managed_base + managed_pages * PAGE_SIZE) return 0;
    i = (a - managed_base) / PAGE_SIZE;
    if (!page_is_used(i) || a < (uint64)&_kernel_end) return 0;
    fdt = platform_fdt_address(); fdt_size = platform_fdt_size();
    if (fdt && fdt_size && fdt <= (uint64)-1 - fdt_size && a < fdt + fdt_size && a + PAGE_SIZE > fdt) return 0;
    mark_page(i, 0); ++available_pages; return 1;
}
uint64 physmem_total_pages(void) { return allocator_ready ? managed_pages : 0; }
uint64 physmem_free_pages(void) { return allocator_ready ? available_pages : 0; }
