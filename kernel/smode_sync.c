/*
 * Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 *
 * Single-hart S-mode synchronisation primitives.
 */
#include "../include/smode_sync.h"

#define SSTATUS_SIE (1UL << 1)

unsigned long smode_irq_save(void)
{
    unsigned long previous;
    const unsigned long mask = SSTATUS_SIE;

    __asm__ volatile ("csrrc %0, sstatus, %1"
                      : "=r"(previous)
                      : "r"(mask)
                      : "memory");
    return previous & mask;
}

void smode_irq_restore(unsigned long state)
{
    if ((state & SSTATUS_SIE) != 0) {
        const unsigned long mask = SSTATUS_SIE;
        __asm__ volatile ("csrs sstatus, %0" :: "r"(mask) : "memory");
    }
}

unsigned long smode_spin_lock_irqsave(smode_spinlock_t *lock)
{
    unsigned long irq_state = smode_irq_save();
    unsigned int previous;

    /*
     * A-extension AMO acquire semantics pair with the release AMO below.
     * Interrupts remain disabled while waiting, preventing same-hart
     * interrupt handlers from deadlocking on a lock held by interrupted code.
     */
    do {
        __asm__ volatile ("amoswap.w.aq %0, %2, (%1)"
                          : "=r"(previous)
                          : "r"(&lock->value), "r"(1U)
                          : "memory");
    } while (previous != 0U);

    return irq_state;
}

void smode_spin_unlock_irqrestore(smode_spinlock_t *lock,
                                  unsigned long irq_state)
{
    unsigned int previous;
    __asm__ volatile ("amoswap.w.rl %0, zero, (%1)"
                      : "=r"(previous)
                      : "r"(&lock->value)
                      : "memory");
    (void)previous;
    smode_irq_restore(irq_state);
}

static unsigned long smode_read_sstatus(void)
{
    unsigned long value;
    __asm__ volatile ("csrr %0, sstatus" : "=r"(value));
    return value;
}

int smode_sync_selftest(void)
{
    static smode_spinlock_t lock = SMODE_SPINLOCK_INITIALIZER;
    unsigned long saved;
    unsigned long original;

    /* Verify disabled state is preserved. */
    __asm__ volatile ("csrci sstatus, 2" ::: "memory");
    saved = smode_spin_lock_irqsave(&lock);
    if ((smode_read_sstatus() & SSTATUS_SIE) != 0 || lock.value != 1U)
        return 0;
    smode_spin_unlock_irqrestore(&lock, saved);
    if ((smode_read_sstatus() & SSTATUS_SIE) != 0 || lock.value != 0U)
        return 0;

    /* No supervisor interrupt sources are enabled during this check. */
    __asm__ volatile ("csrs sstatus, %0" :: "r"(SSTATUS_SIE) : "memory");
    original = smode_read_sstatus() & SSTATUS_SIE;
    saved = smode_spin_lock_irqsave(&lock);
    if ((smode_read_sstatus() & SSTATUS_SIE) != 0 || lock.value != 1U)
        return 0;
    smode_spin_unlock_irqrestore(&lock, saved);
    if ((smode_read_sstatus() & SSTATUS_SIE) != original || lock.value != 0U)
        return 0;

    __asm__ volatile ("csrci sstatus, 2" ::: "memory");
    return 1;
}
