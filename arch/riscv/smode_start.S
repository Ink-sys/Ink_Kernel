/* Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 *
 * OpenSBI enters the supervisor payload with:
 *   a0 = boot hart ID
 *   a1 = physical address of the device tree blob (FDT)
 * The first implementation supports hart 0 and a bare address space.
 */
.section .text.init
.align 2
.global _start
.type _start, @function

_start:
    /* This initial platform contract deliberately supports one hart. */
    bnez a0, .Lsecondary_hart_wait
    mv s0, a1

    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop

    la sp, _stack_top
    andi sp, sp, -16

    /* Initialise BSS before publishing the FDT pointer to C. */
    la t0, __bss_start
    la t1, __bss_end
.Lclear_bss:
    bgeu t0, t1, .Lbss_done
    sb zero, 0(t0)
    addi t0, t0, 1
    j .Lclear_bss

.Lbss_done:
    la t0, smode_boot_fdt_pointer
    sd s0, 0(t0)
    call smode_kmain

.Lhalt:
    wfi
    j .Lhalt

.Lsecondary_hart_wait:
    wfi
    j .Lsecondary_hart_wait

.size _start, . - _start
