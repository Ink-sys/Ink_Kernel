# Ink OS 1.0.0 Engineering Roadmap

**Document status:** Planning baseline  
**Repository:** `Ink-sys/Ink_Kernel`  
**Initial reference platform:** QEMU `virt`, RV64, one hart  
**Kernel architecture target:** OpenSBI + S-mode kernel + U-mode applications  
**Release target:** Ink OS 1.0.0 (not scheduled)

This roadmap defines the engineering work required to evolve Ink Kernel into a first stable Ink OS release. It is not a claim that the listed features exist. Work is complete only when implementation, documentation, and repeatable tests satisfy the relevant gate.

## 1. Product and scope decisions

### Initial supported configuration

- RV64 RISC-V.
- QEMU `virt` as the first reference machine.
- OpenSBI firmware and an S-mode kernel.
- Single-hart operation initially.
- U-mode applications with a documented system-call ABI.
- FPU and vector extensions remain disabled until context management is designed and tested.

The existing direct-boot M-mode image remains a separate development/reference target. Do not relabel it as the production S-mode kernel or silently remove it.

### Release principles

1. Correctness before feature count.
2. A green CI run is evidence for the tests it actually executes, not proof of general stability.
3. Every subsystem needs documented interfaces, failure behaviour, and tests.
4. No SMP claim until per-hart state, atomic ordering, interrupt interactions, and concurrency tests exist.
5. No hardware compatibility claim without testing on that hardware.
6. Keep experimental, pre-release, and stable claims distinct.

## 2. Phase roadmap and exit gates

### Phase 1 — CPU, traps, interrupts, and synchronisation

**Purpose:** Establish safe control flow before adding complex kernel concurrency.

Current verified work:
- [x] Dedicated OpenSBI/S-mode boot path on QEMU `virt`.
- [x] FDT hand-off and initial supervisor-state checks.
- [x] S-mode trap entry and controlled delegated breakpoint.
- [x] Integer-register preservation test across the delegated trap.
- [x] SBI TIME timer setup using FDT timebase frequency.
- [x] Three repeated supervisor timer deliveries verified in CI run #114.

Remaining:
- [ ] Test additional synchronous exception classes and document fatal/recoverable policy.
- [x] Implement interrupt save/restore helpers that restore the previous SIE state.
- [ ] Add a general documented atomic API beyond the AMO operation currently used by the lock.
- [x] Implement a single-hart IRQ-safe spinlock with an explicit non-recursive/deadlock policy.
- [x] Test interrupt-state restoration and lock/unlock behaviour in QEMU CI run #123.
- [ ] Document unsupported FPU/vector context and enforce the disabled policy.

**Exit gate:** All remaining tests pass in CI; trap and interrupt behaviour is documented; no SMP claim is made.

### Phase 2 — Physical and virtual memory

- [x] Define the initial Sv39, physical-memory ownership, identity-map transition, and validation design in [PHASE2_MEMORY_DESIGN.md](PHASE2_MEMORY_DESIGN.md).
- [ ] Implement and test the specified physical address map, kernel image layout, RAM discovery, and reserved-memory policy.
- [ ] Harden FDT parsing and cover malformed/truncated trees.
- [ ] Generalise physical page allocation beyond the current first-bank/identity-map assumptions.
- [ ] Implement page-table creation, mapping, unmapping, and permission changes.
- [ ] Establish kernel virtual address layout and controlled transition to paging.
- [ ] Implement page-fault diagnostics and a defined fault policy.
- [ ] Add kernel heap allocation with alignment, overflow, and exhaustion tests.
- [ ] Add memory isolation tests proving user mappings cannot access protected kernel memory.

**Exit gate:** Repeated boot with virtual memory enabled, allocator/page-table tests, permission enforcement tests, and fault diagnostics pass.

### Phase 3 — Execution, processes, and system calls

- [ ] Define process, thread, and saved-context data structures.
- [ ] Implement supervisor context switching with full required state preservation.
- [ ] Define scheduler policy and timer interaction.
- [ ] Implement a minimal single-hart scheduler and deterministic task-switch tests.
- [ ] Define a versioned syscall ABI and validate user pointers/arguments.
- [ ] Implement U-mode entry and return paths.
- [ ] Implement ELF loading with bounds and segment-permission validation.
- [ ] Test isolation between two user tasks and controlled task termination.

**Exit gate:** Multiple isolated U-mode tasks run, yield/pre-empt as specified, use documented syscalls, and cannot directly access kernel memory.

### Phase 4 — Platform and device infrastructure

- [ ] Define device model and driver interfaces.
- [ ] Parse device-tree nodes and interrupt descriptions with bounds checks.
- [ ] Add supervisor external interrupt-controller support appropriate to QEMU `virt`.
- [ ] Refactor UART into the driver model.
- [ ] Add VirtIO transport and required block-device support.
- [ ] Define timeout, reset, and device-error behaviour.
- [ ] Keep board-specific code behind platform interfaces.

**Exit gate:** Required devices are discovered from FDT and pass functional and error-path tests on the reference platform.

### Phase 5 — Storage and filesystem

- [ ] Define block I/O request and completion interfaces.
- [ ] Implement a QEMU VirtIO block driver.
- [ ] Select and document an initial filesystem format.
- [ ] Implement mount, lookup, create, read, write, and directory operations as scoped.
- [ ] Add consistency, malformed-image, bounds, and failure tests.
- [ ] Document image creation and safe test procedures.

**Exit gate:** User applications can reliably access persistent files on a disposable QEMU disk image; error cases are handled and documented.

### Phase 6 — User environment

- [ ] Provide a minimal C runtime and syscall wrappers.
- [ ] Implement a program loader and application launch path.
- [ ] Build a user-mode shell, separate from the current kernel debug console.
- [ ] Add a small set of essential user utilities.
- [ ] Define environment, arguments, exit status, and standard I/O behaviour.
- [ ] Document application build and execution workflow.

**Exit gate:** A user can boot the system, launch programs, use the shell, and read/write files without kernel-mode application code.

### Phase 7 — Reliability, security, and compatibility

- [ ] Add systematic unit/integration tests for all supported subsystems.
- [ ] Add boot-loop, allocation-pressure, task-switch, timer, and storage stress tests.
- [ ] Add negative tests for invalid syscalls, invalid pointers, bad ELF files, and device failures.
- [ ] Audit privilege boundaries and every user-to-kernel input path.
- [ ] Define panic, shutdown, and recoverable-error policies.
- [ ] Add reproducible build checks and dependency/version records.
- [ ] Test clean builds from a fresh checkout.
- [ ] Test at least one independent emulator configuration before claiming broader compatibility.
- [ ] Maintain a known-issues and limitations register.

**Exit gate:** All release-blocking tests pass repeatedly; security boundaries have negative tests; known limitations are published.

### Phase 8 — Ink OS 1.0.0 release

- [ ] Freeze the supported hardware/software scope.
- [ ] Freeze public syscall and userspace interfaces or document compatibility policy.
- [ ] Produce reproducible kernel and disk-image artefacts.
- [ ] Publish installation, boot, recovery, and troubleshooting instructions.
- [ ] Publish release notes, known issues, licence notices, and checksums.
- [ ] Verify artefacts from a clean download.
- [ ] Tag the exact tested commit as `v1.0.0`.
- [ ] Do not use the stable label until every release-blocking item in `STABLE_RELEASE_CRITERIA.md` is satisfied.

**Exit gate:** The exact tagged commit and downloadable artefacts pass the release checklist on the declared reference platform.

## 3. Recommended implementation order

Do not start all phases simultaneously. Follow dependency order:

1. Finish Phase 1 synchronisation and exception-policy work.
2. Design Phase 2 address-space and page-table architecture before coding it.
3. Implement and test memory protection.
4. Build context switching and U-mode on top of protected memory.
5. Add device infrastructure and persistent storage.
6. Build userspace and shell.
7. Run reliability/security validation.
8. Prepare the stable release only after the release gate is met.

## 4. Current project status

At the time this document was updated, CI run #123 verified:
- M-mode build and CLI smoke test.
- S-mode build and OpenSBI boot.
- S-mode integer-register preservation test.
- SBI TIME supervisor timer test, with three timer ticks.
- Single-hart IRQ-safe spinlock test, including restoration of previously enabled and disabled SIE states.

This does not yet establish a complete operating system. Virtual memory, U-mode applications, syscalls, scheduling, device framework, filesystem, and userspace are future work.

## 5. Change control

For each milestone:
- Make a small, reviewable change.
- Preserve the known-good M-mode and S-mode regression paths.
- Run CI and inspect logs, not just the badge.
- Update this roadmap only after evidence exists.
- Keep release claims aligned with implemented and tested behaviour.
