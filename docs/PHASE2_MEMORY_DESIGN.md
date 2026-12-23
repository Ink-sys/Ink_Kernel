# Phase 2 — Physical and Virtual Memory Design

**Status:** Design baseline; initial single-hart bitmap allocator API and isolated QEMU self-test implemented. FDT RAM discovery and live-memory integration remain outstanding.  
**Target:** RV64, Sv39, QEMU `virt`, OpenSBI, S-mode, one hart.  
**Page size:** 4 KiB.

This document defines the initial memory-management contract. It deliberately separates the existing M-mode allocator from the future S-mode memory manager. The M-mode implementation is a reference and must not be assumed to provide S-mode virtual-memory support.

## 1. Scope and non-goals

Phase 2 establishes:
- validated physical RAM and reserved-region discovery;
- page-granular physical allocation;
- Sv39 page-table primitives;
- a documented kernel virtual address layout;
- controlled activation of address translation;
- page-fault diagnostics and permission tests.

It does not yet implement user processes, demand paging, swapping, huge pages, SMP allocation, or a general-purpose virtual-memory object system.

## 2. Architectural decisions

| Item | Initial decision |
|---|---|
| ISA | RV64 with `rv64imac_zicsr` baseline |
| Translation | Sv39 (`satp.MODE = 8`) |
| Page size | 4 KiB |
| Page-table levels | 3 |
| Initial hart count | 1 |
| ASID | 0 until address-space switching is designed |
| Initial mappings | Identity map for the kernel and required boot devices |
| User mappings | Not enabled in this phase |
| FPU/vector state | Not enabled; separate context-management work required |

Sv39 virtual addresses must be canonical: bits 63:39 must equal bit 38. Reject non-canonical addresses before walking page tables.

## 3. Boot and physical memory ownership

The S-mode payload is linked at `0x80200000` for the current QEMU/OpenSBI setup. This is a load address, not a complete RAM map. Runtime RAM size and base must come from a validated FDT `/memory` node.

The memory manager must treat these as reserved:
- the complete kernel image, including text, rodata, data, BSS and boot stacks;
- the FDT blob for as long as any kernel code may read it;
- page-table pages;
- allocator metadata;
- firmware/platform-reserved ranges reported by FDT;
- device MMIO ranges (never allocate them as RAM).

All range calculations must use overflow-checked half-open intervals `[start, end)`. Round reservation starts down and ends up to page boundaries. Ignore zero-length ranges only where the FDT binding permits them; malformed ranges must fail validation rather than be silently accepted.

The first implementation supports one contiguous usable RAM bank. The parser must detect additional banks and reject or explicitly report unsupported layouts; it must never silently treat a gap as RAM. Multi-bank support can be added after the single-bank path is tested.

## 4. Physical page allocator contract

The S-mode allocator will expose a small interface:
- initialise from validated RAM and reservation ranges;
- allocate one zeroed 4 KiB page;
- free a page only if it is aligned, inside managed RAM, currently allocated, and not reserved;
- report total and free page counts.

Initial implementation uses static bitmaps (bounded to 1 GiB) and a single-hart API. The current QEMU self-test uses a dedicated aligned BSS arena; it does not yet initialise the allocator from discovered physical RAM. Before general kernel use, FDT RAM discovery and reservations for the live kernel image, FDT, and allocator metadata must be wired into initialisation.

Required invariants:
1. No page outside discovered RAM is returned.
2. No reserved page is returned.
3. A page is never allocated twice.
4. Freeing an unallocated, unaligned, reserved, or out-of-range page fails.
5. Allocation exhaustion returns a defined failure value.
6. Page counters remain consistent after every successful operation.

## 5. Sv39 page-table design

Each page-table page is 4 KiB and contains 512 64-bit PTEs. Use three-level walks (VPN[2], VPN[1], VPN[0]).

PTE fields used in the initial implementation:
- V: valid;
- R/W/X: read, write, execute permissions;
- U: user accessibility (must remain clear for kernel-only mappings);
- G: global, used only where justified;
- A/D: accessed/dirty handling must follow the selected hardware policy.

Do not create a leaf PTE with W=1 and R=0. Reject invalid permission combinations. A valid non-leaf PTE points to a page-table page and must not carry leaf permissions.

Initial API operations:
- create/destroy an address-space root;
- map one aligned 4 KiB page with explicit permissions;
- unmap one page;
- translate a virtual address for diagnostics/tests;
- reject duplicate mappings unless an explicit replacement operation is designed.

Allocation failure during a multi-level mapping must roll back any intermediate page-table pages created by that operation. Unmapping must reclaim empty intermediate tables only when ownership is clear.

## 6. Initial virtual address layout

The first paging milestone uses identity mapping to reduce transition risk. It is not the final user/kernel layout.

| Region | Initial treatment |
|---|---|
| Kernel image and boot stacks | Identity mapped with section-appropriate permissions |
| FDT | Read-only identity mapping while retained |
| RAM not otherwise needed | Unmapped by default after paging transition |
| UART and required QEMU platform MMIO | Explicit device mappings, strongly ordered according to platform requirements |
| Unmapped virtual addresses | Invalid; access must fault |
| User space | Not present in Phase 2 |

Text should be read/execute, rodata read-only, and data/BSS/stacks read/write and non-executable where the linker layout allows reliable section boundaries. Never make the entire address space RWX as a convenience.

The exact MMIO ranges and interrupt-controller mappings must be obtained from the QEMU `virt` device tree, not copied as unexplained constants.

## 7. Safe paging activation sequence

1. Validate FDT and collect RAM/reservation information while translation is off.
2. Reserve the kernel, FDT, stacks, allocator metadata, and all page-table pages.
3. Build an Sv39 root with identity mappings for the executing kernel, active stack, FDT, and devices needed immediately after activation.
4. Validate page-table walks and permission bits before changing `satp`.
5. Disable local interrupts and preserve the previous interrupt-enable state.
6. Write `satp` with MODE=Sv39 and the root PPN; execute `sfence.vma`.
7. Continue through the identity-mapped code and stack.
8. Verify a known mapped address and a deliberately unmapped address using controlled tests.
9. Restore interrupt state only after trap handling and required mappings are confirmed.

If activation fails or a page fault occurs before the handler is ready, emit the available diagnostic state and halt. Do not attempt an unsafe partial rollback after translation is active.

## 8. Page-fault policy

Record `scause`, `sepc`, `stval`, and relevant `sstatus` state. Distinguish instruction, load, and store/AMO page faults. During Phase 2, unexpected kernel page faults are fatal. Controlled tests may recover only from a specifically armed test fault with a known recovery PC; do not make arbitrary kernel faults recoverable.

## 9. Required tests

### FDT and physical allocator
- valid reference FDT;
- bad magic, truncated header, invalid offsets and lengths;
- unsupported cell widths;
- RAM range overflow;
- reserved kernel/FDT/page-table overlap;
- allocation until exhaustion;
- free and reallocate;
- double free, unaligned free and out-of-range free;
- counters and reservation invariants.

### Page tables
- map and translate 4 KiB pages at each Sv39 level boundary;
- read-only, read/write and execute permission encoding;
- reject W without R and non-canonical virtual addresses;
- duplicate map rejection;
- unmap and empty-table reclamation;
- allocation-failure rollback;
- user bit clear for all Phase 2 kernel mappings.

### Paging transition
- boot with the identity map active;
- verify UART output and timer operation after enabling Sv39;
- controlled instruction/load/store fault probes;
- confirm unmapped access faults and protected mappings reject forbidden access;
- repeat QEMU boots to catch nondeterministic transition failures.

## 10. Implementation order

1. Harden and test FDT range parsing without changing the working M-mode boot path.
2. Extract shared, bounded memory-map data structures where that does not pull M-mode dependencies into S-mode.
3. Add S-mode physical allocator and invariant tests.
4. Add page-table primitives and unit-style QEMU tests while paging remains disabled.
5. Build and inspect the identity map.
6. Enable Sv39 behind a dedicated CI test.
7. Add page-fault diagnostics and negative permission tests.
8. Only after Phase 2 exit criteria pass, begin U-mode address spaces.

## 11. Exit gate

Phase 2 is complete only when the allocator, page-table operations, paging transition, and page-fault tests pass in CI, and the supported memory layout and limitations are documented. A successful compile alone is not sufficient.
