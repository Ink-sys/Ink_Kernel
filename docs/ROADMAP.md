# Ink OS v1 — engineering roadmap

This document defines the features and release gates for a small, stable, 64-bit RISC-V operating system.

## Stability and release rules

- Keep `main` buildable; develop in focused branches and review through pull requests.
- A successful compile is not proof of runtime correctness.
- Every subsystem must have documented interfaces, error handling, and automated tests.
- Do not enable a feature by default until its failure paths and resource cleanup are tested.
- Prefer a reliable single-hart configuration for the first stable release. SMP can follow after locking and per-hart state are proven.
- Keep a known-good QEMU `virt` target and toolchain configuration reproducible.
- Record known limitations; do not describe unimplemented or untested features as complete.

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

**Goal:** provide reliable memory primitives and remove fragile platform assumptions.

- Parse the FDT/DTB supplied at boot; discover RAM and device regions.
- Add a physical frame allocator (bitmap, 4 KiB frames) with allocation/free tests.
- Add a kernel heap with alignment, exhaustion, and fragmentation tests.
- Establish stack bounds and guard-page strategy.
- Implement Sv39 page tables, address-space creation/destruction, TLB maintenance, and kernel mappings.
- Enforce user/kernel page permissions and reject invalid user mappings.

**Exit criteria:** allocator tests pass; mapping and permission checks are tested; the kernel can create and destroy isolated address spaces without leaks.

## Phase 3 — Privilege separation and independent applications

**Goal:** run programs outside kernel privilege with a stable application interface.

- Define boot environments: direct `-bios none` bring-up and an SBI/OpenSBI path.
- Establish M-mode platform setup and controlled transition to S-mode.
- Implement S-mode trap handling and timer delivery.
- Define U-mode entry, syscall ABI, argument/return conventions, and safe user-pointer validation.
- Add process structures, lifecycle states, per-process address spaces, and a minimal executable loading format.
- Provide a small user runtime and documented application ABI.

**Exit criteria:** at least two independent user programs can run, use syscalls, and exit; invalid user pointers and faults are contained without corrupting the kernel or another process.

## Phase 4 — Scheduling and device I/O

**Goal:** run multiple tasks predictably and provide reliable console I/O.

- Implement context switching and a preemptive scheduler.
- Start with a single-hart scheduler; add SMP only after synchronization is validated.
- Add PLIC support for external interrupts.
- Add interrupt-driven UART and bounded ring buffers.
- Keep device drivers behind documented interfaces with timeouts and error reporting.

**Exit criteria:** multiple user tasks make progress under timer preemption; stress tests show no context corruption, deadlocks, or unbounded buffer growth.

## Phase 5 — Filesystem and persistent storage

**Goal:** provide durable files and core OS services.

- Add VirtIO block transport and request queue handling.
- Add a VFS interface and a small on-disk filesystem with mount/unmount and error handling.
- Add a minimal init process and user-space shell.
- Add process lifecycle, file descriptors, basic file operations, and a documented user ABI.
- Test persistence across emulator restarts, malformed inputs, full disks, and interrupted I/O.

**Exit criteria:** the system boots init and a shell, creates/reads/writes files, and data remains available after a clean restart; failure cases do not corrupt kernel state.

## Phase 6 — Networking

**Goal:** provide basic, testable network connectivity.

- Add a VirtIO-net driver for the QEMU `virt` target, with bounded queues and safe DMA/buffer ownership.
- Add Ethernet frame handling and ARP.
- Add IPv4, ICMP echo, UDP, and a small TCP implementation only when the lower layers are tested.
- Define a socket-like user API with timeouts and clear error codes.
- Add loopback/unit tests and QEMU network integration tests using an isolated virtual network.
- Keep networking optional at boot so a missing or misconfigured network device cannot prevent startup.

**Exit criteria:** user-space test programs can use loopback and the QEMU virtual network for documented basic operations; malformed packets and device failures are handled without kernel crashes.

## Phase 7 — Developer environment and AI applications

**Goal:** let people create and run their own programs and use network-connected developer tools, including AI applications, without putting application complexity inside the kernel.

- Keep the kernel responsible for isolation, memory, scheduling, device access, and stable system-call interfaces.
- Provide a documented user-space application ABI, executable format, process model, and file APIs before claiming support for third-party apps.
- Build a small user-space runtime and command environment with a compiler/toolchain workflow so developers can build, install, launch, and remove their own projects.
- Provide networking APIs to user applications; network clients and developer tools must run outside kernel privilege.
- Explore an AI application/runtime layer in user space. Start with small CPU-compatible inference workloads; optional accelerators and larger models require separately supported hardware, drivers, memory, and runtime components.
- Keep AI model loading, parsing, and inference out of kernel mode. A faulty model or application must not be able to crash or compromise the kernel.
- Document supported executable formats, languages, libraries, model formats, memory limits, and hardware requirements as they become real and tested.

**Exit criteria:** a developer can build and run at least one independent user application using documented tools; a network client can use the supported network API; and an AI demo runs as a user-space application on a documented supported configuration. None of these capabilities are considered implemented until tested end to end.

## Console, ASCII art, and driver scope

- Keep the UART text console as the reliable baseline.
- Add a small console API for text output, cursor positioning where supported, line editing, and safe scrolling.
- Add optional ANSI-style colour/control-sequence support only when the terminal supports it.
- Add built-in ASCII banners, boxes, status panels, and simple text-mode system information. These are console features, not hardware drivers.
- Keep hardware drivers separate: UART, timer, interrupt controller, VirtIO block, and VirtIO network. Each driver must expose a narrow interface and have isolated tests.
- Do not make decorative console output a dependency for boot or recovery.

## Stable v1 release gates

A release candidate is not stable until all of the following are true:

1. Reproducible clean builds and automated QEMU boot tests pass.
2. Trap, timer, allocator, page-table, syscall, scheduler, and driver tests pass repeatedly.
3. Independent user programs run with enforced address-space and privilege isolation.
4. Preemptive multitasking works without observed register/context corruption or scheduler deadlocks.
5. Filesystem operations work and persistent data survives emulator restart.
6. Networking is tested on an isolated QEMU network; network failure does not block boot.
7. Kernel faults are diagnosable, user faults are contained, and resource cleanup is tested.
8. The documented install/boot steps, user ABI, supported devices, and known limitations match the actual implementation.

## Current implementation status

The existing v0.1.0 foundation boots in M-mode, provides a UART CLI, saves/restores integer trap context, and has a QEMU machine timer tick. It does not yet implement virtual memory, user mode, syscalls, independent applications, scheduling, filesystem storage, networking, or AI application/runtime support. Those features must be implemented and validated in the phases above before they can be claimed as available.
