# Ink OS 1.0.0 Stable Release Criteria

**Status:** Not release-ready — planning checklist  
**Reference platform:** RV64 QEMU `virt`, OpenSBI, single hart  
**Release label:** Stable only after every blocking criterion is met.

This checklist is a release gate, not a feature wish-list. An unchecked item blocks the stable release unless it is explicitly marked not applicable with a documented engineering rationale.

## A. Boot and platform

- [ ] Clean build succeeds from a fresh checkout using documented toolchain versions.
- [ ] OpenSBI reliably loads and enters the S-mode kernel.
- [ ] FDT parsing validates bounds and malformed input.
- [ ] Boot failures produce useful diagnostics.
- [ ] Kernel image, memory map, and supported platform are documented.
- [ ] Repeated cold boots pass on the declared reference platform.

## B. CPU, traps, and interrupts

- [ ] Full required integer context is preserved across traps and context switches.
- [ ] Synchronous exceptions have documented fatal/recoverable policies and tests.
- [ ] SBI TIME setup, delivery, cancellation, and error paths are tested.
- [ ] Interrupt save/restore helpers preserve the previous interrupt state.
- [ ] Atomic primitives have documented memory-order semantics and tests.
- [ ] Spinlocks have a documented single-hart interrupt policy and tests.
- [ ] Unsupported FPU/vector use is disabled or fully context-managed.

## C. Memory and isolation

- [ ] Physical allocator handles all declared RAM regions and reservations.
- [ ] Page-table mapping/unmapping and permission changes are tested.
- [ ] Kernel and user address spaces are isolated.
- [ ] User mode cannot read or write protected kernel memory.
- [ ] Page faults are diagnosed and follow a documented policy.
- [ ] Heap allocator handles exhaustion, alignment, and invalid requests safely.

## D. Processes and system calls

- [ ] Scheduler behaviour and task states are documented.
- [ ] Context switching preserves all enabled architectural state.
- [ ] U-mode entry and return are tested.
- [ ] Syscall ABI is documented and versioned.
- [ ] Syscall arguments and user pointers are validated.
- [ ] Invalid syscalls and task termination are tested.
- [ ] Multiple user tasks cannot corrupt one another's memory.

## E. Devices and storage

- [ ] Required devices are discovered and configured through documented platform data.
- [ ] Interrupt-controller operation is tested.
- [ ] UART and block-device drivers handle errors and timeouts.
- [ ] Filesystem operations are tested against malformed and failing media images.
- [ ] Persistent data survives reboot on the supported disk image.

## F. Userspace

- [ ] Program loader validates ELF headers, segments, sizes, and permissions.
- [ ] Minimal runtime and syscall wrappers are documented.
- [ ] User shell and essential utilities run outside kernel privilege.
- [ ] Standard input/output, arguments, and exit status behave as documented.

## G. Reliability and security

- [ ] Regression suite passes on the exact release candidate commit.
- [ ] Stress tests cover timer activity, memory pressure, task switching, and storage.
- [ ] Negative tests cover malformed inputs and privilege-boundary violations.
- [ ] No known release-blocking defects remain.
- [ ] Panic, shutdown, and recovery behaviour are documented.
- [ ] Supported configuration and unsupported features are explicit.
- [ ] No SMP, board, or driver support is claimed without corresponding tests.

## H. Release engineering

- [ ] Build is reproducible from a clean checkout.
- [ ] Release artefacts are generated from the exact tagged source commit.
- [ ] Checksums are published and independently verified.
- [ ] Installation, boot, recovery, and troubleshooting instructions are complete.
- [ ] Release notes and known limitations are published.
- [ ] Licence and third-party notices are included.
- [ ] A clean download of the artefacts passes the documented smoke tests.
- [ ] The stable tag is created only after all blocking items above pass.

## Release decision

A green CI badge alone is insufficient. The release owner must review the exact commit, test evidence, artefacts, and known-issues list. If any blocking criterion is not met, keep the project labelled experimental or pre-release.
