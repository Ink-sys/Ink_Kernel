# Phase 1 Engineering Preparation

**Status:** M-mode baseline retained; S-mode boot, FDT hand-off, and controlled delegated breakpoint test pass in GitHub Actions run #99. Full S-mode register-preservation testing and SBI TIME integration remain outstanding.  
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
- [x] Confirm hart 0, `0x80200000` load address, 16-byte stack alignment, bare `satp`, and supervisor-interrupt-disabled entry assumptions in the QEMU CI run.
- [x] Keep the `-bios none` M-mode path available as a separate bring-up target.

### P1.2 — Supervisor trap entry and dispatch

- [x] Introduce an S-mode trap vector using `stvec`.
- [x] Define a trap-frame layout shared by assembly and C.
- [ ] Verify complete integer-register preservation with a dedicated test.
- [x] Dispatch a controlled delegated breakpoint exception (cause 3), capturing `scause`, `sepc`, and `stval`.
- [x] Return from the controlled breakpoint using `sret` after advancing the saved `sepc` by the decoded 2- or 4-byte instruction length.
- [x] Keep the S-mode `ecall` distinction explicit: S-mode `ecall` requests an SBI service from M-mode firmware; U-mode `ecall` will be tested after U-mode entry exists.

### P1.3 — SBI timer integration

- [ ] Use the SBI TIME extension to request the next timer event from S-mode.
- [ ] Check SBI return values and handle unsupported/error cases.
- [ ] Handle supervisor timer interrupts and maintain a monotonic tick count.
- [ ] Test repeated timer delivery and interrupted execution resumption.
- [ ] Avoid carrying M-mode CLINT register assumptions into the S-mode timer driver.

### P1.4 — Synchronisation foundation

- [ ] Define interrupt save/restore helpers for local critical sections.
- [ ] Implement atomic primitives after confirming compiler and ISA support.
- [ ] Add a single-hart spinlock with a documented interrupt interaction policy.
- [ ] Do not claim SMP safety before per-hart state, memory ordering, lock ownership, and deadlock policy are designed and tested.

### P1.5 — Floating-point and vector policy

- [x] Keep FPU and vector use disabled in the initial kernel configuration.
- [ ] Specify context ownership and save/restore rules before enabling either extension.

## 4. Test plan and acceptance criteria

| Area | Required evidence |
| --- | --- |
| Boot contract | OpenSBI starts the S-mode image and the kernel confirms expected privilege state |
| Trap frame | Dedicated test checks preservation of every saved integer register |
| Synchronous exception | Controlled test captures cause, PC, and trap value and follows the documented policy |
| Timer | Repeated SBI timer events arrive; tick count advances and interrupted execution resumes |
| Critical section | Interrupt state is restored to its prior state |
| Atomics and spinlock | Deterministic single-hart tests cover acquire/release and lock/unlock |
| Regression | Existing M-mode checks remain separate from S-mode coverage |

A successful compile is necessary but not sufficient. Each test must be repeatable under the documented QEMU command and must fail clearly when its assertion is violated.

## 5. Current verified boundary

GitHub Actions run #99 passed the current M-mode build and QEMU CLI smoke test, then built and booted the S-mode image through OpenSBI. The S-mode log confirmed supervisor privilege, FDT hand-off, and a controlled delegated breakpoint test. This does not yet prove full register preservation or timer interrupt handling.

The M-mode timer remains QEMU `virt`-specific and uses a fixed timebase assumption. It is a reference implementation, not the S-mode SBI timer.

## 6. Definition of Phase 1 done

- [x] OpenSBI boots the dedicated S-mode kernel target on QEMU `virt`.
- [ ] S-mode trap entry/return passes a complete integer-register preservation test.
- [ ] Synchronous exception diagnostics are covered by tests.
- [ ] SBI TIME timer interrupts are repeatable and do not corrupt interrupted execution.
- [ ] Critical-section interrupt-state handling is tested.
- [ ] Atomic and spinlock primitives pass deterministic single-hart tests.
- [x] CI runs S-mode checks alongside, but separately from, legacy M-mode checks.
- [x] Documentation distinguishes implemented features from planned work.
