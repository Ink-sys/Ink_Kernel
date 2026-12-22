# Ink Kernel — OS foundation roadmap

This roadmap defines the dependency order for turning Ink Kernel into a kernel on which a first small operating system can be built.

## Release philosophy

- Keep `main` buildable.
- Develop substantial work on focused branches and review through pull requests.
- A passing compile is not proof of runtime correctness.
- Do not claim OS readiness until memory isolation, privilege transitions, syscalls, scheduling, and a usable user-space contract are tested.

## Phase 1 — CPU control, traps, interrupts, and synchronization

**Goal:** establish reliable control flow when interrupts and exceptions occur.

- [x] M-mode trap entry saves and restores integer registers and returns with `mret`.
- [x] QEMU hart-0 machine timer driver and tick counter.
- [x] CLI exposes timer ticks for a basic runtime assertion.
- [ ] Add focused trap-frame and timer tests, including exception diagnostics.
- [ ] Add interrupt-safe critical-section and atomic spinlock primitives.
- [ ] Define and test the policy for FPU/vector context before enabling those extensions.

**Exit criteria:** repeatable timer interrupts, correct return to interrupted code, no lost/corrupt integer context, and tested synchronization primitives.

## Phase 2 — Platform discovery and memory management

**Goal:** remove fragile platform assumptions and provide memory primitives required by processes.

- Parse the FDT/DTB supplied at boot; discover RAM and device regions.
- Add a physical frame allocator (start with a bitmap and 4 KiB frames).
- Add a kernel heap with allocation/free tests.
- Establish stack bounds and guard-page strategy.
- Implement Sv39 page tables, address-space creation/destruction, TLB maintenance, and kernel mappings.

**Exit criteria:** allocator tests pass; mappings and permission checks are tested; kernel can create and destroy isolated address spaces.

## Phase 3 — Privilege separation and program execution

**Goal:** define a stable contract between the kernel and applications.

- Define boot environments: direct `-bios none` bring-up and an SBI/OpenSBI path.
- Establish M-mode platform setup and controlled transition to S-mode.
- Implement S-mode trap handling and timer delivery.
- Define U-mode entry, syscall ABI, argument/return conventions, and safe user-pointer validation.
- Add process/address-space structures and a minimal executable loading format.

**Exit criteria:** a user program can start in U-mode, request a kernel service through `ecall`, and return safely without gaining kernel privilege.

## Phase 4 — Scheduling and device I/O

**Goal:** run more than one independent task and use devices without constant polling.

- Implement context switching and a preemptive scheduler.
- Add per-hart state, secondary-hart startup, atomics, and spinlocks for SMP.
- Add PLIC support for external interrupts.
- Add interrupt-driven UART and bounded ring buffers.

**Exit criteria:** multiple user tasks make progress under timer preemption; device interrupts and shared structures pass stress tests.

## Phase 5 — Storage and first OS services

**Goal:** provide enough services to build a small usable OS environment.

- Add VirtIO block transport and request queue handling.
- Add VFS interfaces and a first filesystem or initramfs.
- Add a minimal init process and user-space shell.
- Add process lifecycle, basic file operations, and a documented user ABI.
- Expand CI with unit tests, fault-injection tests, and end-to-end boot tests.

**Exit criteria:** the kernel boots a minimal user-space system, starts an init program, runs a shell, and performs basic file operations in QEMU.

## Current v0.1.0 status

v0.1.0 is the first kernel-foundation milestone. It boots in M-mode, provides a UART CLI, saves/restores integer trap context, and has a QEMU machine timer tick. It is **not yet an OS-ready kernel** because memory management, virtual memory, user mode, syscalls, and scheduling are not implemented.
