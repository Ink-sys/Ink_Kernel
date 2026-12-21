/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

#ifndef INK_TRAP_H
#define INK_TRAP_H

/* Register snapshot layout created by arch/riscv/trap.S. */
typedef struct {
    unsigned long x[32];
} riscv_trap_frame_t;

void machine_trap_handler(const riscv_trap_frame_t *frame);

#endif
