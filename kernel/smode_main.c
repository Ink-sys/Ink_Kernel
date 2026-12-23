/*
 * Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 *
 * S-mode bring-up, delegated breakpoint/register tests, and SBI TIME test.
 */
#include "../io/uart.h"
#include "../include/log.h"
#include "../include/smode_trap.h"
#include "../include/smode_sync.h"
#include "../include/smode_physmem.h"

#define FDT_MAGIC 0xd00dfeedUL
#define FDT_BEGIN_NODE 1U
#define FDT_END_NODE 2U
#define FDT_PROP 3U
#define FDT_NOP 4U
#define FDT_END 9U
#define FDT_MAX_SIZE (2UL * 1024UL * 1024UL)
#define SBI_EXT_TIME 0x54494D45UL
#define SBI_SET_TIMER 0UL
#define SCAUSE_INTERRUPT (1UL << 63)
#define SCAUSE_SUPERVISOR_TIMER 5UL
#define SIE_STIE (1UL << 5)
#define SSTATUS_SIE (1UL << 1)

unsigned long smode_boot_fdt_pointer;
static volatile unsigned long smode_breakpoint_count;
static volatile unsigned long smode_illegal_instruction_count;
static volatile int smode_allow_illegal_instruction_test;
static volatile unsigned long smode_timer_ticks;
static volatile int smode_timer_failed;
volatile unsigned long smode_trap_debug_sp;
volatile unsigned long smode_trap_debug_gp;
volatile unsigned long smode_trap_debug_scause;

static void smode_log_hex(const char *label, unsigned long value)
{
    static const char digits[] = "0123456789abcdef";
    char buffer[17];
    unsigned int i;

    for (i = 0; i < 16; ++i) {
        buffer[15U - i] = digits[value & 0xFUL];
        value >>= 4;
    }
    buffer[16] = 0;
    uart_puts(label);
    uart_puts(buffer);
    uart_putc('\r');
    uart_putc('\n');
}

static unsigned int fdt_read_be32(const unsigned char *p)
{
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) |
           ((unsigned int)p[2] << 8) | (unsigned int)p[3];
}

static int fdt_string_equal(const char *value, unsigned int limit,
                             const char *expected)
{
    unsigned int i = 0;
    while (expected[i] != '\0') {
        if (i >= limit || value[i] != expected[i])
            return 0;
        ++i;
    }
    return i < limit && value[i] == '\0';
}

static unsigned int fdt_align4(unsigned int value)
{
    return (value + 3U) & ~3U;
}

/* Read /cpus/timebase-frequency without depending on the M-mode platform code. */
static unsigned long smode_fdt_timebase_frequency(unsigned long address)
{
    const unsigned char *fdt = (const unsigned char *)address;
    const unsigned char *structure;
    const char *strings;
    unsigned int total, struct_offset, strings_offset, strings_size;
    unsigned int struct_size, pos = 0, depth = 0, cpus_depth = 0;

    if (address == 0 || fdt_read_be32(fdt) != FDT_MAGIC)
        return 0;

    total = fdt_read_be32(fdt + 4);
    struct_offset = fdt_read_be32(fdt + 8);
    strings_offset = fdt_read_be32(fdt + 12);
    strings_size = fdt_read_be32(fdt + 32);
    struct_size = fdt_read_be32(fdt + 36);

    if (total < 40U || total > FDT_MAX_SIZE ||
        struct_offset > total || struct_size > total - struct_offset ||
        strings_offset > total || strings_size > total - strings_offset)
        return 0;

    structure = fdt + struct_offset;
    strings = (const char *)(fdt + strings_offset);

    while (pos <= struct_size && struct_size - pos >= 4U) {
        unsigned int token = fdt_read_be32(structure + pos);
        pos += 4U;

        if (token == FDT_BEGIN_NODE) {
            const char *name = (const char *)(structure + pos);
            unsigned int len = 0;

            while (len < struct_size - pos && name[len] != '\0')
                ++len;
            if (len == struct_size - pos)
                return 0;

            ++depth;
            if (depth == 2U && len >= 4U &&
                name[0] == 'c' && name[1] == 'p' &&
                name[2] == 'u' && name[3] == 's' &&
                (len == 4U || name[4] == '@'))
                cpus_depth = depth;

            pos = fdt_align4(pos + len + 1U);
            if (pos > struct_size)
                return 0;
        } else if (token == FDT_END_NODE) {
            if (depth == cpus_depth)
                cpus_depth = 0;
            if (depth == 0)
                return 0;
            --depth;
        } else if (token == FDT_PROP) {
            unsigned int length, name_offset;
            const char *property;

            if (struct_size - pos < 8U)
                return 0;
            length = fdt_read_be32(structure + pos);
            name_offset = fdt_read_be32(structure + pos + 4U);
            pos += 8U;
            if (length > struct_size - pos || name_offset >= strings_size)
                return 0;
            property = strings + name_offset;

            if (depth == cpus_depth && cpus_depth != 0 &&
                fdt_string_equal(property, strings_size - name_offset,
                                 "timebase-frequency") && length == 4U)
                return fdt_read_be32(structure + pos);

            pos = fdt_align4(pos + length);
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
    return 0;
}

static unsigned long smode_read_time(void)
{
    unsigned long value;
    __asm__ volatile ("rdtime %0" : "=r"(value));
    return value;
}

/* SBI TIME extension: a0=absolute deadline, a6=FID, a7=EID. */
static int smode_sbi_set_timer(unsigned long deadline)
{
    register unsigned long a0 __asm__("a0") = deadline;
    register unsigned long a1 __asm__("a1");
    register unsigned long a6 __asm__("a6") = SBI_SET_TIMER;
    register unsigned long a7 __asm__("a7") = SBI_EXT_TIME;

    __asm__ volatile ("ecall"
                      : "+r"(a0), "=r"(a1)
                      : "r"(a6), "r"(a7)
                      : "memory");
    return a0 == 0;
}

int smode_register_results_check(const unsigned long *registers,
                                 unsigned long expected_sp)
{
    unsigned int reg;

    if (registers[0] != 0 || registers[2] != expected_sp)
        return 0;

    for (reg = 1; reg < 32; ++reg) {
        if (reg == 2)
            continue;
        if (registers[reg] != (0x100UL + reg))
            return 0;
    }
    return 1;
}

void smode_trap_handler(smode_trap_frame_t *frame)
{
    if ((frame->scause & SCAUSE_INTERRUPT) != 0) {
        unsigned long cause = frame->scause & ~SCAUSE_INTERRUPT;

        if (cause == SCAUSE_SUPERVISOR_TIMER) {
            unsigned long now = smode_read_time();
            unsigned long interval = 1UL;

            ++smode_timer_ticks;
            /* The frequency is recorded before interrupts are enabled. */
            extern unsigned long smode_timer_interval;
            interval = smode_timer_interval;
            if (interval == 0 || now > (~0UL - interval) ||
                !smode_sbi_set_timer(now + interval)) {
                smode_timer_failed = 1;
                __asm__ volatile ("csrc sie, %0" :: "r"(SIE_STIE) : "memory");
            }
            return;
        }
    }

    if (frame->scause == 2UL && smode_allow_illegal_instruction_test) {
        frame->sepc += 4UL;
        ++smode_illegal_instruction_count;
        return;
    }

    /*
     * OpenSBI delegates breakpoint exceptions (cause 3) to S-mode on
     * QEMU virt. Decode compressed and 32-bit instruction lengths.
     */
    if (frame->scause == 3UL) {
        const volatile unsigned short *instruction =
            (const volatile unsigned short *)frame->sepc;
        frame->sepc += ((*instruction & 3U) == 3U) ? 4UL : 2UL;
        ++smode_breakpoint_count;
        return;
    }

    log_error("Unhandled S-mode trap; kernel halted");
    smode_log_hex("scause=0x", frame->scause);
    smode_log_hex("sepc=0x", frame->sepc);
    smode_log_hex("stval=0x", frame->stval);
    smode_log_hex("raw_sp=0x", smode_trap_debug_sp);
    smode_log_hex("raw_gp=0x", smode_trap_debug_gp);
    smode_log_hex("raw_scause=0x", smode_trap_debug_scause);
    for (;;)
        __asm__ volatile ("wfi");
}

int smode_illegal_instruction_test(void)
{
    smode_illegal_instruction_count = 0;
    smode_allow_illegal_instruction_test = 1;
    __asm__ volatile (".word 0xffffffff" ::: "memory");
    smode_allow_illegal_instruction_test = 0;
    return smode_illegal_instruction_count == 1UL;
}

unsigned long smode_timer_interval;

static int smode_timer_test(void)
{
    unsigned long frequency = smode_fdt_timebase_frequency(
        smode_boot_fdt_pointer);
    unsigned long interval;
    volatile unsigned long progress = 0;

    if (frequency < 10UL)
        return 0;

    interval = frequency / 10UL; /* 100 ms between test interrupts. */
    if (interval == 0)
        interval = 1;
    smode_timer_interval = interval;
    smode_timer_ticks = 0;
    smode_timer_failed = 0;

    if (!smode_sbi_set_timer(smode_read_time() + interval))
        return 0;

    __asm__ volatile ("csrs sie, %0" :: "r"(SIE_STIE) : "memory");
    __asm__ volatile ("csrs sstatus, %0" :: "r"(SSTATUS_SIE) : "memory");

    while (smode_timer_ticks < 3UL && !smode_timer_failed) {
        ++progress;
        __asm__ volatile ("wfi" ::: "memory");
    }

    __asm__ volatile ("csrci sstatus, 2" ::: "memory");
    __asm__ volatile ("csrc sie, %0" :: "r"(SIE_STIE) : "memory");
    (void)smode_sbi_set_timer(~0UL);

    return !smode_timer_failed && smode_timer_ticks >= 3UL && progress != 0;
}

void smode_kmain(void)
{
    unsigned long supervisor_status;
    unsigned long translation_control;
    unsigned long vector_address = (unsigned long)&smode_trap_vector;
    int registers_ok;
    int timer_ok;

    uart_init();

    __asm__ volatile ("csrr %0, sstatus" : "=r"(supervisor_status));
    __asm__ volatile ("csrr %0, satp" : "=r"(translation_control));
    __asm__ volatile ("csrw stvec, %0" :: "r"(vector_address) : "memory");
    __asm__ volatile ("csrw sie, zero" ::: "memory");
    __asm__ volatile ("csrci sstatus, 2" ::: "memory");

    log_info("Ink S-mode kernel entered");
    log_info("Supervisor privilege confirmed");
    log_info("Initial address translation mode: bare");

    if (translation_control != 0)
        log_warn("Unexpected active address translation at kernel entry");

    if ((supervisor_status & SSTATUS_SIE) != 0)
        log_warn("Supervisor interrupts were enabled at kernel entry");
    else
        log_info("Supervisor interrupts are disabled at kernel entry");

    if (smode_boot_fdt_pointer != 0)
        log_info("OpenSBI FDT hand-off received");
    else
        log_warn("OpenSBI FDT pointer is null");

    registers_ok = smode_register_preservation_test();
    if (registers_ok && smode_breakpoint_count == 1)
        log_info("S-mode integer register preservation test: PASS");
    else
        log_error("S-mode integer register preservation test: FAIL");

    if (smode_illegal_instruction_test())
        log_info("S-mode illegal-instruction exception test: PASS");
    else
        log_error("S-mode illegal-instruction exception test: FAIL");

    if (smode_phys_allocator_selftest())
        log_info("S-mode physical page allocator test: PASS");
    else
        log_error("S-mode physical page allocator test: FAIL");

    if (smode_sync_selftest())
        log_info("S-mode IRQ-safe spinlock test: PASS");
    else
        log_error("S-mode IRQ-safe spinlock test: FAIL");

    timer_ok = smode_timer_test();
    if (timer_ok) {
        log_info("S-mode SBI TIME interrupt test: PASS");
        smode_log_hex("S-mode timer ticks: 0x", smode_timer_ticks);
    } else {
        log_error("S-mode SBI TIME interrupt test: FAIL");
    }

    for (;;)
        __asm__ volatile ("wfi");
}
