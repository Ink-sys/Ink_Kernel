# Phase 1 Engineering Preparation

**Status:** P1.1 boot verification and initial P1.2 delegated breakpoint trap test implemented; CI verification pending  
**Target architecture:** OpenSBI firmware, RV64 S-mode kernel, U-mode applications  
**Initial platform:** QEMU `virt`, one hart  
**Working branch:** `main`

## 1. Architecture decision

Ink OS v1 will use the following privilege model:

1. OpenSBI executes in M-mode and provides the Supervisor Binary Interface (SBI).
2. OpenSBI transfers control to the Ink kernel in S-mode.
3. The kernel owns S-mode traps, supervisor interrupt handling, memory management, scheduling, and device policy.
4. Applications execute in U-mode and request privileged services through a documented system-call ABI.
5. The first supported configuration is single-hart RV64 on QEMU `virt`. SMP and FPU/vector context support remain out of scope until their prerequisites are designed and tested.

The existing direct-boot M-mode kernel remains a bring-up reference while the S-mode path is developed. It must not be silently relabelled as an S-mode implementation.

## 2. Phase 1 objective

Establish reliable exception and interrupt control flow for the future S-mode kernel, and define synchronisation primitives that can be tested before concurrent kernel subsystems depend on them.

Phase 1 is complete only when the S-mode trap path, timer delivery, context preservation, and critical-section behaviour have repeatable tests.

## 3. Work packages

### P1.1 — S-mode boot contract

- [x] Add a separate S-mode image and initial OpenSBI/QEMU boot entry; automated runtime verification is pending.
- [x] Define the initial hart ID (`a0`) and FDT pointer (`a1`) hand-off contract in the S-mode entry code.
- [x] Record hart-0, `0x80200000` load-address, 16-byte stack alignment, bare `satp`, and supervisor-interrupt-disabled assumptions in the implementation.
- Keep the current `-bios none` M-mode path available as a separate legacy bring-up target until the new path is proven.

### P1.2 — Supervisor trap entry and dispatch

- [x] Introduce an S-mode trap vector using `stvec`.
- [x] Define a documented trap-frame layout shared by assembly and C.
- [ ] Verify complete integer-register preservation with a dedicated test.
- [x] Dispatch a controlled delegated breakpoint exception (cause 3) using `scause`; capture `sepc` and `stval` in the frame.
- [x] Return from the controlled breakpoint using `sret` after advancing the saved `sepc`.
- [x] Document that S-mode `ecall` is an SBI request handled by M-mode firmware, not the S-mode trap-vector test; U-mode `ecall` (cause 8) will be tested after U-mode entry exists.
- Keep unexpected exceptions diagnosable and fail safely; do not add recovery behaviour without a defined policy.

### P1.3 — SBI timer integration

- Use the SBI TIME extension to request the next timer event from S-mode.
- Treat the SBI call interface and error return values as explicit dependencies.
- Handle supervisor timer interrupts and maintain a monotonic tick count.
- Avoid carrying the current M-mode CLINT register assumptions into the S-mode timer driver.
- Keep timer frequency and conversion assumptions explicit; do not hard-code an undocumented timebase.

### P1.4 — Synchronisation foundation

- Define interrupt save/restore helpers for local critical sections.
- Implement atomic primitives using the RISC-V A extension only after confirming the build target and compiler support.
- Add a simple single-hart spinlock with a documented interrupt interaction policy.
- Do not claim SMP safety in this phase. Per-hart state, memory ordering, lock ownership, and deadlock policy need separate design before SMP.

### P1.5 — Floating-point and vector policy

- Keep FPU and vector use disabled in the initial kernel configuration.
- Document the initial policy: no kernel or user use until context ownership, save/restore, and lazy/eager switching rules are specified.
- Add tests only when the relevant architectural state is deliberately enabled.

## 4. Test plan and acceptance criteria

| Area | Required evidence |
| --- | --- |
| Boot contract | OpenSBI starts the S-mode image and the kernel confirms expected privilege state |
| Trap frame | Register-preservation test demonstrates that trap entry/return does not corrupt integer state |
| Synchronous exception | Controlled test captures cause, PC, and trap value and follows the documented fatal policy |
| Timer | Repeated SBI timer events arrive; tick count advances and interrupted execution resumes |
| Critical section | Interrupt state is restored exactly to its prior state, including nested use if nesting is supported |
| Atomics and spinlock | Deterministic single-hart tests cover acquire/release and lock/unlock paths |
| Regression | Existing M-mode bring-up checks remain available and are not mistaken for S-mode test coverage |

A successful compile is necessary but not sufficient. Each test must be repeatable under the documented QEMU command and must fail clearly when its assertion is violated.

## 5. Proposed implementation order

1. Add a separate S-mode build and boot target without replacing the current M-mode target.
2. Confirm the OpenSBI hand-off and S-mode entry state.
3. Add S-mode trap assembly and a minimal diagnostic dispatcher.
4. Add SBI TIME timer scheduling and interrupt handling.
5. Add trap-frame and timer regression tests.
6. Define interrupt-state helpers, then add atomic and spinlock primitives with tests.
7. Update the roadmap only when implementation and test evidence justify changing status markers.

## 6. Repository and review rules

- Make authorised Phase 1 changes directly on `main`, as requested by the project owner. Inspect current files and validate each focused change before committing.
- Keep changes focused and reviewable. Avoid broad directory restructuring during the trap/timer bring-up.
- Preserve the current M-mode path until the S-mode path has independent passing tests.
- Do not mark a work package complete based only on source code existing.
- Record exact toolchain, OpenSBI, QEMU, and command versions in the implementation documentation once selected.
- Keep the existing M-mode path intact. Treat S-mode work as unverified until the dedicated CI boot test passes.

## 7. Current known boundary

The current repository retains an M-mode QEMU bring-up kernel alongside a separately tested S-mode entry. Its trap return uses `mret`, and its timer relies on QEMU `virt` CLINT-compatible addresses and a fixed timebase assumption. Those components are useful as a reference but do not satisfy the S-mode/OpenSBI contract. Phase 1 must add and validate the S-mode path rather than changing privilege labels or reusing M-mode CSR and interrupt logic unchanged.

## 8. Definition of Phase 1 done

- [x] OpenSBI boots the dedicated S-mode kernel target on QEMU `virt` (CI run #81 passed).
- [ ] S-mode trap entry/return passes register-preservation tests.
- [ ] Synchronous exception diagnostics report the required CSRs.
- [ ] SBI TIME timer interrupts are repeatable and do not corrupt interrupted execution.
- [ ] Critical-section interrupt-state handling is tested.
- [ ] Atomic and spinlock primitives pass deterministic single-hart tests.
- [ ] CI runs the S-mode tests separately from legacy M-mode checks.
- [ ] Documentation accurately distinguishes implemented features from planned work.
