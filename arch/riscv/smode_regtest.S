/*
 * Dedicated S-mode integer register preservation test.
 * Saves the caller's ABI state, loads distinct sentinels into x1 and x3-x31,
 * executes one delegated breakpoint, records every integer register, and
 * asks C to verify the captured values. x2 is checked against the stack
 * pointer at the breakpoint. x0 is architecturally constant zero.
 */
.section .text
.align 2
.global smode_register_preservation_test
.type smode_register_preservation_test, @function

smode_register_preservation_test:
    addi sp, sp, -416
    sd ra,    0(sp)
    sd s0,    8(sp)
    sd s1,   16(sp)
    sd s2,   24(sp)
    sd s3,   32(sp)
    sd s4,   40(sp)
    sd s5,   48(sp)
    sd s6,   56(sp)
    sd s7,   64(sp)
    sd s8,   72(sp)
    sd s9,   80(sp)
    sd s10,  88(sp)
    sd s11,  96(sp)
    sd gp,  104(sp)
    sd tp,  112(sp)
    sd sp,  120(sp)

    li ra,  0x101
    li gp,  0x103
    li tp,  0x104
    li t0,  0x105
    li t1,  0x106
    li t2,  0x107
    li s0,  0x108
    li s1,  0x109
    li a0,  0x10a
    li a1,  0x10b
    li a2,  0x10c
    li a3,  0x10d
    li a4,  0x10e
    li a5,  0x10f
    li a6,  0x110
    li a7,  0x111
    li s2,  0x112
    li s3,  0x113
    li s4,  0x114
    li s5,  0x115
    li s6,  0x116
    li s7,  0x117
    li s8,  0x118
    li s9,  0x119
    li s10, 0x11a
    li s11, 0x11b
    li t3,  0x11c
    li t4,  0x11d
    li t5,  0x11e
    li t6,  0x11f

    ebreak

    /* Capture x0-x31 before using any general-purpose register as scratch. */
    sd zero, 128(sp)
    sd ra,   136(sp)
    sd sp,   144(sp)
    sd gp,   152(sp)
    sd tp,   160(sp)
    sd t0,   168(sp)
    sd t1,   176(sp)
    sd t2,   184(sp)
    sd s0,   192(sp)
    sd s1,   200(sp)
    sd a0,   208(sp)
    sd a1,   216(sp)
    sd a2,   224(sp)
    sd a3,   232(sp)
    sd a4,   240(sp)
    sd a5,   248(sp)
    sd a6,   256(sp)
    sd a7,   264(sp)
    sd s2,   272(sp)
    sd s3,   280(sp)
    sd s4,   288(sp)
    sd s5,   296(sp)
    sd s6,   304(sp)
    sd s7,   312(sp)
    sd s8,   320(sp)
    sd s9,   328(sp)
    sd s10,  336(sp)
    sd s11,  344(sp)
    sd t3,   352(sp)
    sd t4,   360(sp)
    sd t5,   368(sp)
    sd t6,   376(sp)

    mv a0, sp
    addi a0, a0, 128
    ld a1, 120(sp)
    call smode_register_results_check

    /* Restore the caller's callee-saved state and fixed ABI registers. */
    ld ra,    0(sp)
    ld s0,    8(sp)
    ld s1,   16(sp)
    ld s2,   24(sp)
    ld s3,   32(sp)
    ld s4,   40(sp)
    ld s5,   48(sp)
    ld s6,   56(sp)
    ld s7,   64(sp)
    ld s8,   72(sp)
    ld s9,   80(sp)
    ld s10,  88(sp)
    ld s11,  96(sp)
    ld gp,  104(sp)
    ld tp,  112(sp)
    addi sp, sp, 416
    ret

.size smode_register_preservation_test, . - smode_register_preservation_test
