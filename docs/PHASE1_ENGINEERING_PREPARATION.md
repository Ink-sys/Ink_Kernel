# Phase 1 Engineering Preparation

**Status:** S-mode boot, FDT hand-off, controlled breakpoint handling, full integer-register preservation, repeated SBI TIME timer delivery, and a tested single-hart IRQ-safe spinlock are verified in CI. Broader exception coverage and a general atomic API remain outstanding.  
**Target architecture:** OpenSBI firmware, RV64 S-mode kernel, U-mode applications  
**Initial platform:** QEMU `virt`, one hart  
**Working branch:** `main`

## 1. Architecture decision

1. OpenSBI executes in M-mode and provides the Supervisor Binary Interface (SBI).
2. OpenSBI transfers control to the Ink kernel in S-mode.
3. The kernel owns S-mode traps, supervisor interrupt handling, memory management, scheduling, and device policy.
4. Applications will execute in U-mode and request privileged services through a documented system-call ABI.
5. The first supported configuration is single-hart RV64 on QEMU `virt`. SMP and FPU/vector context support remain out of scope until their prerequisites are designed and tested.

The existing direct-boot M-mode kernel remains a separate bring-up reference. It must not be silently relabelled as an S-mode implementation.

## 2. Phase 1 objective

Establish reliable exception and interrupt control flow for the future S-mode kernel, and define synchronisation primitives that can be tested before concurrent kernel subsystems depend on them.

Phase 1 is complete only when the S-mode trap path, timer delivery, context preservation, and critical-section behaviour have repeatable tests.

## 3. Work packages

### P1.1 — S-mode boot contract

- [x] Add a separate S-mode image and OpenSBI/QEMU boot entry.
- [x] Define the initial hart ID (`a0`) and FDT pointer (`a1`) hand-off contract.
- [x] Confirm hart 0, `0x80200000` load address, 16-byte stack alignment, bare `satp`, and supervisor-interrupt-disabled entry assumptions in QEMU CI.

### P1.2 — Supervisor trap entry and dispatch

- [x] Introduce an S-mode trap vector using `stvec`.
- [x] Define a trap-frame layout shared by assembly and C.
- [x] Add a dedicated test that loads distinct sentinel values into x1 and x3-x31, triggers a delegated breakpoint, and checks the saved values after `sret`; x0 and x2 are checked separately.
- [x] Dispatch the controlled delegated breakpoint exception (cause 3), capturing `scause`, `sepc`, and `stval`.
- [x] Decode 16-bit compressed and 32-bit breakpoint instruction lengths before advancing `sepc`.
- [ ] Test other synchronous exception classes and define recovery policies before implementing recovery.

### P1.3 — SBI timer integration

- [x] Parse `/cpus/timebase-frequency` from the OpenSBI FDT hand-off.
- [x] Use the SBI TIME extension to request absolute timer deadlines from S-mode.
- [x] Check SBI return values and stop the timer test safely on errors.
- [x] Handle supervisor timer interrupts and maintain a tick count.
- [x] Test three repeated timer deliveries and resumed kernel execution in QEMU CI.
- [x] Keep the S-mode timer independent of M-mode CLINT register assumptions.

### P1.4 — Synchronisation foundation

- [x] Define interrupt save/restore helpers that preserve the previous SIE state.
- [ ] Add a general atomic API; the spinlock currently uses RISC-V A-extension AMOs directly.
- [x] Add a single-hart non-recursive IRQ-safe spinlock with a documented interrupt interaction policy.
- [x] Test lock acquisition/release and restoration of previously enabled and disabled SIE states in CI run #123.
- [ ] Do not claim SMP safety before per-hart state, memory ordering, lock ownership, and deadlock policy are designed and tested.

### P1.5 — Floating-point and vector policy

- [x] Keep FPU and vector use disabled in the initial kernel configuration.
- [ ] Specify context ownership and save/restore rules before enabling either extension.

## 4. Test plan and acceptance criteria

| Area | Required evidence |
| --- | --- |
| Boot contract | OpenSBI starts the S-mode image and the kernel confirms expected privilege state |
| Trap frame | Dedicated test checks x0-x31 across a delegated trap, including the stack pointer |
| Synchronous exception | Controlled test captures cause, PC, and trap value and follows the documented policy |
| Timer | Repeated SBI timer events arrive; tick count advances and interrupted execution resumes |
| Critical section | Interrupt state is restored to its prior state |
| Atomics and spinlock | Deterministic single-hart tests cover acquire/release and lock/unlock |
| Regression | Existing M-mode checks remain separate from S-mode coverage |

A successful compile is necessary but not sufficient. Each test must be repeatable under the documented QEMU command and must fail clearly when its assertion is violated.

## 5. Current verified boundary

CI run #114 passed the M-mode build and CLI smoke test, S-mode build, OpenSBI boot, full integer-register preservation test, and SBI TIME supervisor timer test. The QEMU log explicitly reports `S-mode SBI TIME interrupt test: PASS` and a timer tick count of 3.

The M-mode timer remains QEMU `virt`-specific and uses a fixed timebase assumption. It is a reference implementation, not the S-mode SBI timer.

## 6. Definition of Phase 1 done

- [x] OpenSBI boots the dedicated S-mode kernel target on QEMU `virt`.
- [x] S-mode trap entry/return passes a complete integer-register preservation test in CI.
- [ ] Synchronous exception diagnostics are covered by tests.
- [x] SBI TIME timer interrupts are repeatable and do not corrupt interrupted execution in CI.
- [ ] Critical-section interrupt-state handling is tested.
- [ ] Atomic and spinlock primitives pass deterministic single-hart tests.
- [x] CI runs S-mode checks separately from legacy M-mode checks.
- [x] Documentation distinguishes implemented features from planned work.
