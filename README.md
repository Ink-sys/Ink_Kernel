# Ink Kernel

**Ink Kernel v0.1.0** is the first planned foundation release of an experimental 64-bit RISC-V kernel. Its long-term purpose is to provide the kernel layer on which a small operating system can be built.

At this stage it boots on the QEMU `virt` machine in Machine Mode (M-mode). It is a kernel-development foundation, **not yet a complete OS-ready platform**: user mode, virtual memory, physical memory allocation, scheduling, system calls, and storage are still future milestones.

## Project ownership and license

**Main creator and project copyright holder:** Abhay Pratap Singh Sengar.

Unless a file or third-party component states otherwise, original Ink Kernel source code and documentation are © 2026 Abhay Pratap Singh Sengar. This attribution does not replace or override the GNU Affero General Public License v3.0. Third-party components remain governed by their own licenses.

## v0.1.0 foundation features

- RV64 startup and kernel entry point
- BSS initialization and 16-byte-aligned kernel stack
- Machine-mode trap vector with integer register save/restore and `mret`
- Fatal diagnostics for unhandled traps (`mcause`, `mepc`, and `mtval`)
- QEMU `virt` machine timer driver with a periodic tick counter
- CLI `ticks` command for observing delivered timer interrupts
- 16550-compatible UART console with polling input
- Interactive CLI with backspace and a 127-character command limit
- INFO, WARN, and ERROR logging; panic handler; kernel assertions
- GitHub Actions build and QEMU smoke test, including a timer-tick assertion

## Project structure

```text
arch/riscv/   RISC-V startup, trap entry, and linker script
kernel/       Kernel entry, logging, panic, traps, and timer
io/           UART driver and command-line interface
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

```sh
make
```

Output: `build/ink.elf`.

Clean generated output:

```sh
make clean
```

## Run in QEMU

```sh
qemu-system-riscv64 -machine virt -nographic -bios none -kernel build/ink.elf
```

At the `ink>` prompt, try `help`, `info`, `echo hello`, `version`, and `ticks`.

Exit QEMU with `Ctrl-A`, then `X` when using `-nographic`.

## Timer and trap scope

The current timer implementation targets hart 0 on QEMU `virt` and assumes a 10 MHz timebase with the QEMU CLINT-compatible register layout. It is not yet discovered through the device tree and is not portable to arbitrary RISC-V boards.

The trap entry saves the integer register context, dispatches the machine timer interrupt, restores the saved context, and executes `mret`. Unexpected synchronous exceptions and unsupported interrupts remain fatal. This is not yet a general exception-recovery system. FPU/vector state is not saved; the current build target does not enable those extensions.

## Roadmap toward an OS-capable kernel

The intended dependency order is:

1. **CPU and interrupt foundation:** robust trap frames, timer, synchronization, interrupt tests.
2. **Platform and memory:** FDT discovery, physical allocator, heap, stack guards, Sv39 virtual memory.
3. **Privilege and execution:** S-mode transition, SBI/boot abstraction, U-mode, syscalls, process structures.
4. **Multitasking and devices:** scheduler, SMP, PLIC, interrupt-driven UART.
5. **Storage and user-facing OS services:** VirtIO block, VFS/filesystem, initramfs, and a richer shell.

A kernel can be called a practical base for a first OS only after the memory, privilege, syscall, scheduling, and user-space interfaces are implemented and tested. v0.1.0 is the beginning of that foundation, not the finish line.

See [docs/ROADMAP.md](docs/ROADMAP.md) for milestone definitions.

## Automated checks

GitHub Actions builds the ELF, boots QEMU, exercises CLI commands, checks that the timer tick count is nonzero, and uploads the kernel artifact. This is a focused integration test, not a substitute for additional unit tests, emulators, or hardware validation.

## Disclaimer

Ink Kernel is experimental software supplied **“AS IS” and without warranty of any kind**, to the maximum extent permitted by applicable law. It may contain bugs or incomplete features and is not intended for production, safety-critical, or mission-critical use. Test in an isolated emulator or disposable environment first.

## License

GNU Affero General Public License v3.0. See [LICENSE](LICENSE).
