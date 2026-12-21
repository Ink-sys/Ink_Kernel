/* Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

.section .text
.align 4
.global machine_trap_vector
.type machine_trap_vector, @function

/*
 * Machine-mode trap entry.
 * Save the integer register context in a 16-byte-aligned 256-byte frame.
 * The C handler is deliberately non-returning for now: unexpected traps
 * are reported and halt the kernel until recoverable traps are implemented.
 */
machine_trap_vector:
    addi sp, sp, -256
    sd ra,   8(sp)
    sd t0,  40(sp)
    addi t0, sp, 256
    sd t0,  16(sp)
    sd gp,  24(sp)
    sd tp,  32(sp)
    sd t1,  48(sp)
    sd t2,  56(sp)
    sd s0,  64(sp)
    sd s1,  72(sp)
    sd a0,  80(sp)
    sd a1,  88(sp)
    sd a2,  96(sp)
    sd a3, 104(sp)
    sd a4, 112(sp)
    sd a5, 120(sp)
    sd a6, 128(sp)
    sd a7, 136(sp)
    sd s2, 144(sp)
    sd s3, 152(sp)
    sd s4, 160(sp)
    sd s5, 168(sp)
    sd s6, 176(sp)
    sd s7, 184(sp)
    sd s8, 192(sp)
    sd s9, 200(sp)
    sd s10, 208(sp)
    sd s11, 216(sp)
    sd t3, 224(sp)
    sd t4, 232(sp)
    sd t5, 240(sp)
    sd t6, 248(sp)

    mv a0, sp
    call machine_trap_handler

1:
    wfi
    j 1b

.size machine_trap_vector, . - machine_trap_vector
