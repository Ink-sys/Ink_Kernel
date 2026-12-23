# Ink Kernel

**Ink Kernel v0.1.0** is an experimental 64-bit RISC-V kernel. It is a kernel bring-up project, not yet a complete operating system.

The established console image boots on QEMU `virt` in Machine Mode (M-mode). A separate OpenSBI/S-mode image validates supervisor entry, FDT hand-off, delegated breakpoint handling, integer-register preservation, and SBI TIME supervisor timer delivery. The S-mode image is still an experimental kernel foundation, not a complete operating system. Virtual memory, U-mode applications, system calls, scheduling, and storage are not implemented.

## Project ownership and licence

**Main creator and project copyright holder:** Abhay Pratap Singh Sengar.

Unless a file or third-party component states otherwise, original Ink Kernel source code and documentation are © 2026 Abhay Pratap Singh Sengar. This attribution does not replace or override the GNU Affero General Public License v3.0. Third-party components remain governed by their own licences.

## Current M-mode kernel features

- RV64 startup, kernel entry point, BSS initialisation, and aligned kernel stack
- Machine-mode trap vector with integer register save/restore and `mret`
- Fatal diagnostics for unhandled traps (`mcause`, `mepc`, and `mtval`)
- QEMU `virt` machine timer with a periodic tick counter
- 16550-compatible UART console with polling input
- Interactive command-line interface with backspace and a 127-character command limit
- ANSI terminal clear and banner colour helpers
- INFO, WARN, and ERROR logging; panic handler; kernel assertions
- Boot-time FDT parsing for the first RAM bank and `meminfo` reporting
- A 4 KiB physical page allocator with kernel/FDT reservations and a `memtest` smoke test

## S-mode bring-up status

The separate S-mode image currently:
- enters supervisor mode through OpenSBI on QEMU `virt`
- confirms the FDT hand-off and initial bare address-translation state
- installs an S-mode trap vector
- handles one controlled delegated breakpoint and advances `sepc` by the decoded instruction length

The latest verified CI run (#114) passes the full integer-register preservation test and a three-tick SBI TIME supervisor-interrupt test. General exception recovery, synchronisation primitives, virtual memory, and U-mode support remain future work.

## Kernel console

The serial console displays the prompt:

```text
<INK>
```

Available commands:

| Command | Description |
| --- | --- |
| `help` | List available commands |
| `about` | Show a short project summary |
| `banner` | Display the ASCII banner |
| `clear` | Clear the terminal (ANSI/VT100 compatible terminal) |
| `echo TEXT` | Print text |
| `info` | Show architecture, platform, privilege mode, and console |
| `status` | Show running status and delivered timer ticks |
| `version` | Show the kernel version |
| `ticks` | Show delivered machine timer interrupts |
| `uptime` | Show an estimate based on the configured QEMU timer frequency |
| `meminfo` | Show the discovered physical RAM region and FDT address |
| `memtest` | Allocate two distinct pages, free them, and verify the free-page count is restored |

This is a kernel command interface, not a filesystem shell. File and directory operations are unavailable because a filesystem and storage layer have not been implemented.

## Project structure

```text
arch/riscv/   RISC-V startup, trap entry, and linker scripts
kernel/       Kernel entry, logging, panic, traps, memory, and timer
io/           UART driver, console helpers, and command-line interface
include/      Shared kernel interfaces
build/        Generated kernel ELF files (ignored by Git)
docs/         Architecture and development roadmap
.github/      CI workflows
```

## Engineering roadmap and release status

The planned path to Ink OS 1.0.0 is documented in [Ink OS 1.0.0 Engineering Roadmap](docs/INK_OS_1.0_ROADMAP.md). The stable-release gate is defined in [Stable Release Criteria](docs/STABLE_RELEASE_CRITERIA.md). The Phase 2 memory architecture is specified in [Physical and Virtual Memory Design](docs/PHASE2_MEMORY_DESIGN.md). These documents describe future work; unchecked items are not implemented claims. Ink Kernel remains experimental and is not currently a stable operating system.

## Requirements

On Debian/Ubuntu:

```sh
sudo apt update
sudo apt install -y make gcc-riscv64-unknown-elf qemu-system-misc opensbi
```

## Build

Build the M-mode console image:

```sh
make
```

Output: `build/ink.elf`.

Build the separate OpenSBI/S-mode image:

```sh
make smode
```

Output: `build/ink-smode.elf`.

Clean generated output:

```sh
make clean
```

## Run the M-mode image in QEMU

```sh
qemu-system-riscv64 -machine virt -nographic -bios none -kernel build/ink.elf
```

At the `<INK>` prompt, try `help`, `info`, `meminfo`, `memtest`, `status`, `version`, `ticks`, and `uptime`.

Exit QEMU with `Ctrl-A`, then `X` when using `-nographic`.

## Physical memory scope

The boot FDT parser discovers the first RAM bank. The physical page allocator manages up to the first 1 GiB of that bank in 4 KiB pages using a statically allocated bitmap. It reserves the kernel image and boot FDT before exposing pages. Returned page addresses are physical addresses cast to pointers under the current QEMU `virt` identity-address assumption; this is not a virtual-memory allocator. The allocator is single-hart only, has no locking, does not yet parse all FDT reserved-memory regions or multiple RAM banks, and is not a general board-support implementation. `memtest` is a boot-console smoke test, not exhaustive allocator verification.

## Timer and trap scope

The M-mode timer targets hart 0 on QEMU `virt` and assumes a 10 MHz timebase with the QEMU CLINT-compatible register layout. It is not yet discovered through the device tree and is not portable to arbitrary RISC-V boards.

The M-mode trap entry saves integer register context, dispatches the machine timer interrupt, restores the saved context, and executes `mret`. FPU/vector state is not saved; those extensions are not enabled in the current build.

The S-mode test suite currently covers a controlled delegated breakpoint, full integer-register preservation across that trap, and repeated SBI TIME supervisor timer delivery. Other synchronous exception classes and interrupt-safe synchronisation are not yet complete.

## Automated checks

GitHub Actions builds the M-mode image, boots QEMU, exercises the command interface, checks memory and timer smoke tests, then builds the S-mode image and checks OpenSBI boot, supervisor entry, FDT hand-off, integer-register preservation, and SBI TIME timer delivery. These are focused integration tests, not substitutes for broader unit tests, other emulators, or hardware validation.

## Disclaimer

Ink Kernel is experimental software supplied **“AS IS” and without warranty of any kind**, to the maximum extent permitted by applicable law. It may contain bugs or incomplete features and is not intended for production, safety-critical, or mission-critical use. Test in an isolated emulator or disposable environment first.

## Licence

GNU Affero General Public License v3.0. See [LICENSE](LICENSE).
