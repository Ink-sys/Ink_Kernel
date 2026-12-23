/*
 * Ink supervisor-mode trap entry.
 * Frame: x[0..31], sepc, scause, stval, sstatus (36 x 8 bytes).
 * The frame is 16-byte aligned before calling C.
 */
.section .text
.align 4
.global smode_trap_vector
.type smode_trap_vector, @function

smode_trap_vector:
    addi sp, sp, -288

    /* Save temporaries before using one to construct the original SP. */
    sd t0,    40(sp)
    sd t1,    48(sp)
    sd zero,   0(sp)
    sd ra,     8(sp)
    addi t0, sp, 288
    sd t0,    16(sp)
    sd gp,    24(sp)
    sd tp,    32(sp)
    sd t2,    56(sp)
    sd s0,    64(sp)
    sd s1,    72(sp)
    sd a0,    80(sp)
    sd a1,    88(sp)
    sd a2,    96(sp)
    sd a3,   104(sp)
    sd a4,   112(sp)
    sd a5,   120(sp)
    sd a6,   128(sp)
    sd a7,   136(sp)
    sd s2,   144(sp)
    sd s3,   152(sp)
    sd s4,   160(sp)
    sd s5,   168(sp)
    sd s6,   176(sp)
    sd s7,   184(sp)
    sd s8,   192(sp)
    sd s9,   200(sp)
    sd s10,  208(sp)
    sd s11,  216(sp)
    sd t3,   224(sp)
    sd t4,   232(sp)
    sd t5,   240(sp)
    sd t6,   248(sp)

    csrr t0, sepc
    sd t0, 256(sp)
    csrr t0, scause
    sd t0, 264(sp)
    csrr t0, stval
    sd t0, 272(sp)
    csrr t0, sstatus
    sd t0, 280(sp)

    /* Preserve raw entry state independently of the C frame pointer. */
    la t1, smode_trap_debug_sp
    sd sp, 0(t1)
    la t1, smode_trap_debug_gp
    sd gp, 0(t1)
    ld t0, 264(sp)
    la t1, smode_trap_debug_scause
    sd t0, 0(t1)

    mv a0, sp
    call smode_trap_handler

    ld t0, 256(sp)
    csrw sepc, t0
    ld t0, 280(sp)
    csrw sstatus, t0

    ld ra,     8(sp)
    ld gp,    24(sp)
    ld tp,    32(sp)
    ld t1,    48(sp)
    ld t2,    56(sp)
    ld s0,    64(sp)
    ld s1,    72(sp)
    ld a0,    80(sp)
    ld a1,    88(sp)
    ld a2,    96(sp)
    ld a3,   104(sp)
    ld a4,   112(sp)
    ld a5,   120(sp)
    ld a6,   128(sp)
    ld a7,   136(sp)
    ld s2,   144(sp)
    ld s3,   152(sp)
    ld s4,   160(sp)
    ld s5,   168(sp)
    ld s6,   176(sp)
    ld s7,   184(sp)
    ld s8,   192(sp)
    ld s9,   200(sp)
    ld s10,  208(sp)
    ld s11,  216(sp)
    ld t3,   224(sp)
    ld t4,   232(sp)
    ld t5,   240(sp)
    ld t6,   248(sp)
    ld t0,    40(sp)

    addi sp, sp, 288
    sret

.size smode_trap_vector, . - smode_trap_vector
