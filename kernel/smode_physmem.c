/* Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 *
 * Single-hart bitmap physical page allocator for the S-mode kernel.
 */
#include "../include/smode_physmem.h"

#define BITMAP_BYTES (SMODE_PHYSMEM_MAX_PAGES / 8UL)
#define SMODE_PHYSMEM_MAX_RESERVATIONS 64UL

static unsigned char allocated[BITMAP_BYTES];
static unsigned char reserved_map[BITMAP_BYTES];
static unsigned long managed_start;
static unsigned long managed_end;
static unsigned long page_count;
static unsigned long free_count;
static int initialised;

static int range_valid(unsigned long start, unsigned long end)
{
    return start < end && (start & (SMODE_PAGE_SIZE - 1UL)) == 0 &&
           (end & (SMODE_PAGE_SIZE - 1UL)) == 0;
}

static int bit_get(const unsigned char *map, unsigned long index)
{
    return (map[index >> 3] >> (index & 7UL)) & 1U;
}

static void bit_set(unsigned char *map, unsigned long index)
{
    map[index >> 3] |= (unsigned char)(1U << (index & 7UL));
}

static void bit_clear(unsigned char *map, unsigned long index)
{
    map[index >> 3] &= (unsigned char)~(1U << (index & 7UL));
}

int smode_phys_init(unsigned long ram_start, unsigned long ram_size,
                    const smode_phys_range_t *reserved,
                    unsigned long reserved_count)
{
    unsigned long i, ram_end;

    initialised = 0;
    if (ram_size == 0 || ram_size > SMODE_PHYSMEM_MAX_BYTES ||
        (ram_start & (SMODE_PAGE_SIZE - 1UL)) != 0 ||
        (ram_size & (SMODE_PAGE_SIZE - 1UL)) != 0 ||
        ram_start > (~0UL - ram_size) ||
        reserved_count > SMODE_PHYSMEM_MAX_RESERVATIONS ||
        (reserved_count != 0 && reserved == 0))
        return 0;

    ram_end = ram_start + ram_size;
    page_count = ram_size / SMODE_PAGE_SIZE;
    if (page_count == 0 || page_count > SMODE_PHYSMEM_MAX_PAGES)
        return 0;

    for (i = 0; i < reserved_count; ++i) {
        if (!range_valid(reserved[i].start, reserved[i].end) ||
            reserved[i].start < ram_start || reserved[i].end > ram_end)
            return 0;
    }

    for (i = 0; i < BITMAP_BYTES; ++i) {
        allocated[i] = 0;
        reserved_map[i] = 0xffU;
    }

    managed_start = ram_start;
    managed_end = ram_end;
    free_count = page_count;

    for (i = 0; i < page_count; ++i)
        bit_clear(reserved_map, i);

    for (i = 0; i < reserved_count; ++i) {
        unsigned long first = (reserved[i].start - ram_start) /
                              SMODE_PAGE_SIZE;
        unsigned long last = (reserved[i].end - ram_start) /
                             SMODE_PAGE_SIZE;
        unsigned long p;
        for (p = first; p < last; ++p) {
            if (!bit_get(reserved_map, p)) {
                bit_set(reserved_map, p);
                --free_count;
            }
        }
    }

    initialised = 1;
    return 1;
}

void *smode_phys_alloc_page(void)
{
    unsigned long i;
    if (!initialised)
        return 0;

    for (i = 0; i < page_count; ++i) {
        if (!bit_get(reserved_map, i) && !bit_get(allocated, i)) {
            unsigned long address = managed_start + i * SMODE_PAGE_SIZE;
            bit_set(allocated, i);
            --free_count;
            {
                unsigned char *p = (unsigned char *)address;
                unsigned long n;
                for (n = 0; n < SMODE_PAGE_SIZE; ++n)
                    p[n] = 0;
            }
            return (void *)address;
        }
    }
    return 0;
}

int smode_phys_free_page(void *page)
{
    unsigned long address = (unsigned long)page;
    unsigned long index;

    if (!initialised || (address & (SMODE_PAGE_SIZE - 1UL)) != 0 ||
        address < managed_start || address >= managed_end)
        return 0;

    index = (address - managed_start) / SMODE_PAGE_SIZE;
    if (bit_get(reserved_map, index) || !bit_get(allocated, index))
        return 0;

    bit_clear(allocated, index);
    ++free_count;
    return 1;
}

unsigned long smode_phys_total_pages(void)
{
    return initialised ? page_count : 0;
}

unsigned long smode_phys_free_pages(void)
{
    return initialised ? free_count : 0;
}

/* Runs against a dedicated aligned arena in kernel BSS while paging is bare. */
static unsigned char test_arena[16UL * SMODE_PAGE_SIZE]
    __attribute__((aligned(SMODE_PAGE_SIZE)));

int smode_phys_allocator_selftest(void)
{
    smode_phys_range_t exclusions[2];
    void *pages[16];
    unsigned long i;

    for (i = 0; i < sizeof(test_arena); ++i)
        test_arena[i] = 0xa5U;

    exclusions[0].start = (unsigned long)test_arena;
    exclusions[0].end = exclusions[0].start + SMODE_PAGE_SIZE;
    exclusions[1].start = exclusions[0].end + 14UL * SMODE_PAGE_SIZE;
    exclusions[1].end = exclusions[1].start + SMODE_PAGE_SIZE;

    if (!smode_phys_init((unsigned long)test_arena, sizeof(test_arena),
                         exclusions, 2UL))
        return 0;
    if (smode_phys_total_pages() != 16UL ||
        smode_phys_free_pages() != 14UL)
        return 0;

    for (i = 0; i < 14UL; ++i) {
        unsigned long j;
        pages[i] = smode_phys_alloc_page();
        if (pages[i] == 0)
            return 0;
        for (j = 0; j < SMODE_PAGE_SIZE; ++j)
            if (((unsigned char *)pages[i])[j] != 0)
                return 0;
    }
    if (smode_phys_alloc_page() != 0 || smode_phys_free_pages() != 0)
        return 0;

    if (!smode_phys_free_page(pages[5]) ||
        smode_phys_free_page(pages[5]) ||
        smode_phys_free_page((void *)((unsigned long)pages[6] + 1UL)) ||
        smode_phys_free_page((void *)(exclusions[0].start)) ||
        smode_phys_free_page((void *)(exclusions[1].end)))
        return 0;

    pages[5] = smode_phys_alloc_page();
    if (pages[5] == 0 || smode_phys_free_pages() != 0)
        return 0;

    for (i = 0; i < 14UL; ++i) {
        if (!smode_phys_free_page(pages[i]))
            return 0;
    }
    return smode_phys_free_pages() == 14UL;
}
