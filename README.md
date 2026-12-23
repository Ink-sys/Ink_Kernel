# Ink Kernel

**Ink Kernel v0.1.0** is an experimental 64-bit RISC-V kernel. The current development focus is the kernel foundation and its interactive serial console; this project is not yet a complete operating system.

The established console image boots on the QEMU `virt` machine in Machine Mode (M-mode). A separate, minimal OpenSBI/S-mode bring-up image is now provided for boot-contract validation; it is not yet a feature-equivalent replacement. User mode, virtual memory, scheduling, system calls, and storage are not implemented. Initial physical RAM discovery and a bounded single-hart physical page allocator are implemented for the current QEMU bring-up target.

## Project ownership and license

**Main creator and project copyright holder:** Abhay Pratap Singh Sengar.

Unless a file or third-party component states otherwise, original Ink Kernel source code and documentation are © 2026 Abhay Pratap Singh Sengar. This attribution does not replace or override the GNU Affero General Public License v3.0. Third-party components remain governed by their own licenses.

## Current kernel features

- RV64 startup, kernel entry point, BSS initialization, and aligned kernel stack
- Machine-mode trap vector with integer register save/restore and `mret`
- Fatal diagnostics for unhandled traps (`mcause`, `mepc`, and `mtval`)
- QEMU `virt` machine timer with a periodic tick counter
- 16550-compatible UART console with polling input
- Interactive command-line interface with backspace and a 127-character command limit
- ANSI terminal clear and banner color helpers
- INFO, WARN, and ERROR logging; panic handler; kernel assertions
- Boot-time FDT parsing for the first RAM bank and `meminfo` reporting\n- A 4 KiB physical page allocator with kernel/FDT reservations and `memtest` smoke test\n- GitHub Actions build and QEMU command-line smoke test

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
| `uptime` | Show an uptime estimate from the timer tick count |\n| `meminfo` | Show the discovered physical RAM region and FDT address |\n| `memtest` | Allocate two distinct pages, free them, and verify the free-page count is restored |

The current `uptime` output is an estimate based on the configured QEMU `virt` timer frequency. It is not a portable real-time clock.

This is a kernel command interface, not a filesystem shell. File and directory operations are not available because a filesystem and storage layer have not been implemented.

## Project structure

```text
arch/riscv/   RISC-V startup, trap entry, and linker script
kernel/       Kernel entry, logging, panic, traps, and timer
io/           UART driver, console helpers, and command-line interface
include/      Shared kernel interfaces
build/        Generated kernel ELF (not source)
docs/         Architecture and development roadmap
.github/      CI workflows
```

## Requirements

On Debian/Ubuntu:

```sh
sudo apt update
sudo apt install -y make gcc-riscv64-unknown-elf qemu-system-misc
```

## Build

Build the existing M-mode console image:

```sh
make
```

Output: `build/ink.elf`.

Build the separate minimal OpenSBI/S-mode image:

```sh
make smode
```

Output: `build/ink-smode.elf`. The S-mode image currently validates entry into supervisor privilege and the FDT hand-off; it does not yet provide the M-mode image's CLI, trap handling, or timer.

Clean generated output:

```sh
make clean
```

## Run in QEMU

```sh
qemu-system-riscv64 -machine virt -nographic -bios none -kernel build/ink.elf
```

At the `<INK>` prompt, try:

```text
help
info
echo hello
status
version
ticks
uptime
```

Exit QEMU with `Ctrl-A`, then `X` when using `-nographic`.

## Physical memory scope\n\nThe boot FDT parser currently discovers the first RAM bank and reports its base and size. The physical page allocator manages up to the first 1 GiB of that bank in 4 KiB pages, using a statically allocated bitmap. It reserves the kernel image and boot FDT before exposing pages. Returned page addresses are physical addresses cast to pointers under the current QEMU `virt` identity-address assumption; this is not a virtual-memory allocator. The allocator is single-hart only and has no locking, does not yet parse all FDT reserved-memory regions or multiple RAM banks, and is not a general board-support implementation. `memtest` is a boot-console smoke test, not exhaustive allocator verification.\n\n## Timer and trap scope

The current timer implementation targets hart 0 on QEMU `virt` and assumes a 10 MHz timebase with the QEMU CLINT-compatible register layout. It is not yet discovered through the device tree and is not portable to arbitrary RISC-V boards.

The trap entry saves the integer register context, dispatches the machine timer interrupt, restores the saved context, and executes `mret`. Unexpected synchronous exceptions and unsupported interrupts remain fatal. This is not yet a general exception-recovery system. FPU/vector state is not saved; the current build target does not enable those extensions.

## Future direction

The longer-term roadmap describes possible kernel milestones beyond the current console-focused work, including platform discovery, memory management, privilege separation, scheduling, and storage. Those components are not claimed as implemented in this release.

See [docs/ROADMAP.md](docs/ROADMAP.md) for planned milestones.

## Automated checks

GitHub Actions builds the M-mode image, boots QEMU, exercises the command interface, checks that the timer tick count is nonzero, then builds the separate S-mode image and checks its OpenSBI/QEMU boot and FDT hand-off. The S-mode test does not yet exercise supervisor traps or SBI timer interrupts. This is a focused integration test, not a substitute for additional unit tests, emulators, or hardware validation.

## Disclaimer

Ink Kernel is experimental software supplied **“AS IS” and without warranty of any kind**, to the maximum extent permitted by applicable law. It may contain bugs or incomplete features and is not intended for production, safety-critical, or mission-critical use. Test in an isolated emulator or disposable environment first.

## License

GNU Affero General Public License v3.0. See [LICENSE](LICENSE).
