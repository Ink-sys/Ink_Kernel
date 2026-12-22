/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#include "../include/platform.h"

#define FDT_MAGIC 0xd00dfeedUL
#define FDT_BEGIN_NODE 1U
#define FDT_END_NODE 2U
#define FDT_PROP 3U
#define FDT_NOP 4U
#define FDT_END 9U
#define FDT_MAX_SIZE (2UL * 1024UL * 1024UL)

uint64 boot_fdt_pointer;

static struct platform_memory discovered_memory;
static int memory_found;
static uint64 active_fdt;
static uint64 active_fdt_size;

static uint32 read_be32(const uint8 *p)
{
    return ((uint32)p[0] << 24) | ((uint32)p[1] << 16) |
           ((uint32)p[2] << 8) | (uint32)p[3];
}

static uint64 read_cells(const uint8 *p, uint32 cells)
{
    uint64 value = 0;
    uint32 i;

    if (cells == 0 || cells > 2)
        return 0;

    for (i = 0; i < cells; ++i)
        value = (value << 32) | read_be32(p + (i * 4U));

    return value;
}

static uint32 align4(uint32 value)
{
    return (value + 3U) & ~3U;
}

static int string_equal(const char *a, const char *b)
{
    while (*a && *b && *a == *b) {
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

int platform_init(uint64 fdt_address)
{
    const uint8 *fdt = (const uint8 *)fdt_address;
    const uint8 *structure;
    const char *strings;
    uint32 total_size, struct_offset, strings_offset, strings_size;
    uint32 struct_size, pos = 0;
    uint32 address_cells = 2, size_cells = 1;
    uint32 depth = 0, memory_depth = 0;
    uint64 memory_base = 0, memory_size = 0;
    int memory_node = 0, device_type_memory = 0;

    memory_found = 0;
    active_fdt = 0;
    active_fdt_size = 0;
    if (fdt_address == 0)
        return 0;

    if (read_be32(fdt) != FDT_MAGIC)
        return 0;

    total_size = read_be32(fdt + 4);
    struct_offset = read_be32(fdt + 8);
    strings_offset = read_be32(fdt + 12);
    strings_size = read_be32(fdt + 32);
    struct_size = read_be32(fdt + 36);

    if (total_size < 40U || total_size > FDT_MAX_SIZE ||
        struct_offset > total_size || struct_size > total_size - struct_offset ||
        strings_offset > total_size || strings_size > total_size - strings_offset)
        return 0;

    structure = fdt + struct_offset;
    strings = (const char *)(fdt + strings_offset);

    while (pos + 4U <= struct_size) {
        uint32 token = read_be32(structure + pos);
        pos += 4U;

        if (token == FDT_BEGIN_NODE) {
            const char *name = (const char *)(structure + pos);
            uint32 name_len = 0;

            while (pos + name_len < struct_size && name[name_len] != '\0')
                ++name_len;
            if (pos + name_len >= struct_size)
                return 0;

            ++depth;
            memory_node = (name_len >= 6U &&
                name[0] == 'm' && name[1] == 'e' && name[2] == 'm' &&
                name[3] == 'o' && name[4] == 'r' && name[5] == 'y' &&
                (name_len == 6U || name[6] == '@'));
            if (memory_node)
                memory_depth = depth;
            device_type_memory = 0;
            pos = align4(pos + name_len + 1U);
            if (pos > struct_size)
                return 0;
        } else if (token == FDT_END_NODE) {
            if (memory_node && memory_depth == depth && device_type_memory &&
                memory_size != 0) {
                discovered_memory.base = memory_base;
                discovered_memory.size = memory_size;
                memory_found = 1;
            }
            if (memory_depth == depth)
                memory_node = 0;
            if (depth == 0)
                return 0;
            --depth;
        } else if (token == FDT_PROP) {
            uint32 length, name_offset;
            const char *property;

            if (pos + 8U > struct_size)
                return 0;
            length = read_be32(structure + pos);
            name_offset = read_be32(structure + pos + 4U);
            pos += 8U;
            if (length > struct_size - pos || name_offset >= strings_size)
                return 0;
            property = strings + name_offset;

            if (depth == 1U && string_equal(property, "#address-cells") &&
                length == 4U) {
                address_cells = read_be32(structure + pos);
            } else if (depth == 1U && string_equal(property, "#size-cells") &&
                       length == 4U) {
                size_cells = read_be32(structure + pos);
            } else if (memory_node && depth == memory_depth &&
                       string_equal(property, "device_type") && length >= 7U &&
                       string_equal((const char *)(structure + pos), "memory")) {
                device_type_memory = 1;
            } else if (memory_node && depth == memory_depth &&
                       string_equal(property, "reg") &&
                       (address_cells == 1U || address_cells == 2U) &&
                       (size_cells == 1U || size_cells == 2U) &&
                       length >= (address_cells + size_cells) * 4U) {
                memory_base = read_cells(structure + pos, address_cells);
                memory_size = read_cells(structure + pos + address_cells * 4U,
                                          size_cells);
                /* Keep the first RAM bank; multi-bank support can follow. */
            }

            pos = align4(pos + length);
            if (pos > struct_size)
                return 0;
        } else if (token == FDT_NOP) {
            continue;
        } else if (token == FDT_END) {
            break;
        } else {
            return 0;
        }
    }

    if (!memory_found)
        return 0;

    active_fdt = fdt_address;
    active_fdt_size = total_size;
    return 1;
}

int platform_get_memory(struct platform_memory *memory)
{
    if (!memory || !memory_found)
        return 0;

    *memory = discovered_memory;
    return 1;
}

uint64 platform_fdt_address(void)
{
    return active_fdt;
}

uint64 platform_fdt_size(void)
{
    return active_fdt_size;
}
