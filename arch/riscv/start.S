/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

.section .text
.align 2
.global _start
.type _start, @function

_start:
    /* QEMU RISC-V direct boot passes hart ID in a0 and the FDT in a1. */
    bnez a0, secondary_hart_wait
    mv s0, a1

    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop

    la sp, _stack_top
    andi sp, sp, -16

    /* Clear .bss before publishing the boot FDT pointer. */
    la t0, __bss_start
    la t1, __bss_end
1:
    bgeu t0, t1, 2f
    sb zero, 0(t0)
    addi t0, t0, 1
    j 1b

2:
    la t0, boot_fdt_pointer
    sd s0, 0(t0)

    la t0, machine_trap_vector
    csrw mtvec, t0
    call kmain

kernel_halt:
    wfi
    j kernel_halt

secondary_hart_wait:
    /* No per-hart stacks or secondary startup protocol exist yet. */
    wfi
    j secondary_hart_wait

.size _start, . - _start
