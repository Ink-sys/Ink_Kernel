/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

.section .text
.align 2
.global _start
.type _start, @function

_start:
    /*
     * The current kernel has one shared boot stack and no per-hart state.
     * Only hart 0 may perform early initialization; park other harts.
     * QEMU's RISC-V -kernel boot convention supplies the hart ID in a0.
     */
    bnez a0, secondary_hart_wait

    /*
     * Initialize gp without linker relaxation. The linker script defines
     * __global_pointer$ in the small-data region.
     */
    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop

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

kernel_halt:
    wfi
    j kernel_halt

secondary_hart_wait:
    /*
     * Secondary harts remain parked until per-hart stacks, synchronization,
     * and an explicit secondary-hart startup protocol are implemented.
     */
    wfi
    j secondary_hart_wait

.size _start, . - _start
