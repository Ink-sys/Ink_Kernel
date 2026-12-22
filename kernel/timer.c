/*
 * Initial QEMU virt machine timer implementation.
 * Hart 0, M-mode, 10 MHz timebase assumption.
 * FDT-based discovery and multi-hart support are future work.
 */
#include "../include/timer.h"

#define CLINT_MTIME     ((volatile unsigned long *)0x0200BFF8UL)
#define CLINT_MTIMECMP  ((volatile unsigned long *)0x02004000UL)
#define TIMER_FREQUENCY 10000000UL
#define TIMER_INTERVAL  TIMER_FREQUENCY

#define MIE_MTIE        (1UL << 7)
#define MSTATUS_MIE     (1UL << 3)

static volatile unsigned long system_ticks;

static void timer_schedule_next(void)
{
    *CLINT_MTIMECMP = *CLINT_MTIME + TIMER_INTERVAL;
}

void timer_init(void)
{
    system_ticks = 0;
    *CLINT_MTIMECMP = ~0UL;
    timer_schedule_next();

    __asm__ volatile ("csrs mie, %0" :: "r"(MIE_MTIE) : "memory");
    __asm__ volatile ("csrs mstatus, %0" :: "r"(MSTATUS_MIE) : "memory");
}

void timer_handle_interrupt(void)
{
    ++system_ticks;
    timer_schedule_next();
}

unsigned long timer_get_ticks(void)
{
    return system_ticks;
}
