/* Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */
#ifndef INK_SMODE_SYNC_H
#define INK_SMODE_SYNC_H

typedef struct {
    volatile unsigned int value;
} smode_spinlock_t;

#define SMODE_SPINLOCK_INITIALIZER { 0U }

/*
 * Single-hart IRQ-safe lock.
 * Non-recursive: never acquire the same lock twice on one hart.
 * Do not use from NMI-like contexts or before trap/stack setup.
 */
unsigned long smode_irq_save(void);
void smode_irq_restore(unsigned long state);
unsigned long smode_spin_lock_irqsave(smode_spinlock_t *lock);
void smode_spin_unlock_irqrestore(smode_spinlock_t *lock,
                                  unsigned long irq_state);
int smode_sync_selftest(void);

#endif
