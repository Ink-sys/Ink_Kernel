/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

.section .text
.align 2
.global _start
.type _start, @function

_start:
    /* Establish a 16-byte-aligned kernel stack. */
    la sp, _stack_top
    andi sp, sp, -16

    /* Clear .bss before entering C code. */
    la t0, __bss_start
    la t1, __bss_end
1:
    bgeu t0, t1, 2f
    sb zero, 0(t0)
    addi t0, t0, 1
    j 1b

2:
    /* Install the machine-mode trap vector before entering C. */
    la t0, machine_trap_vector
    csrw mtvec, t0

    call kmain

3:
    wfi
    j 3b

.size _start, . - _start
