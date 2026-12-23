/* Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */
#ifndef INK_SMODE_TRAP_H
#define INK_SMODE_TRAP_H

typedef struct {
    unsigned long x[32];
    unsigned long sepc;
    unsigned long scause;
    unsigned long stval;
    unsigned long sstatus;
} smode_trap_frame_t;

void smode_trap_vector(void);
void smode_trap_handler(smode_trap_frame_t *frame);
int smode_register_preservation_test(void);
int smode_register_results_check(const unsigned long *registers,
                                 unsigned long expected_sp);

#endif
