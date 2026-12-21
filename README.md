# Ink Kernel

A minimal experimental kernel for the 64-bit RISC-V architecture, designed to run on the QEMU `virt` machine.

## Creator

**Main creator and project copyright holder:** Abhay Pratap Singh Sengar.

Unless a file or third-party component states otherwise, the original Ink Kernel project source code and documentation are © 2026 Abhay Pratap Singh Sengar. Copyright notices are included in the project source and configuration files.

This attribution does not replace or override the project's GNU Affero General Public License v3.0. Anyone using, modifying, or redistributing the covered code must follow that license and its terms. Third-party components remain the property of their respective owners and are governed by their own licenses.

## Current features

- RISC-V startup code and kernel entry point
- BSS initialization and aligned kernel stack
- Machine-mode trap vector with register-context capture
- Trap diagnostics for `mcause`, `mepc`, and `mtval`
- Fatal panic handler for unhandled traps
- Lightweight INFO, WARN, and ERROR logging
- Kernel assertion macro and shared error codes
- 16550-compatible UART console output and polling input
- Interactive serial command-line interface
- Line editing with backspace and a 127-character command limit
- Built-in commands: `help`, `clear`, `echo`, `info`, and `version`
- GitHub Actions build and QEMU CLI smoke test

## Project structure

```text
arch/riscv/   RISC-V startup code, trap entry, and linker script
kernel/       Kernel entry, logging, panic, and trap handling
io/           UART driver and command-line interface
include/      Shared headers
build/        Compiled kernel output
.github/      CI workflows
```

## Requirements

On a Debian/Ubuntu-based system, install the RISC-V bare-metal toolchain, Make, and QEMU:

```sh
sudo apt update
sudo apt install -y make gcc-riscv64-unknown-elf qemu-system-misc
```

## Build

From the repository root:

```sh
make
```

The resulting ELF image is `build/ink.elf`.

To remove generated build output:

```sh
make clean
```

## Run in QEMU

Start the kernel with its UART attached to the terminal:

```sh
qemu-system-riscv64 -machine virt -nographic -bios none -kernel build/ink.elf
```

When the `ink>` prompt appears, try:

| Command | Description |
| --- | --- |
| `help` | List available commands |
| `clear` | Clear a compatible terminal |
| `echo hello` | Print `hello` |
| `info` | Display kernel/platform information |
| `version` | Display the kernel version |

Exit QEMU with `Ctrl-A`, then `X` when using `-nographic`.

## Trap handling status

The machine-mode trap vector is installed during startup. It captures the integer register context, reports the trap cause and relevant machine CSRs, then halts through the panic handler. This is an initial diagnostic implementation: it does not yet return from traps, schedule interrupt handlers, configure a timer, or enable device interrupts.

## Automated checks

The GitHub Actions workflow builds the kernel and runs a QEMU serial-console smoke test. The smoke test checks that the CLI starts and responds to representative commands. It is a basic integration check, not a substitute for manual testing on additional emulators or hardware.

## Current limitations

- Polling UART I/O; no interrupt-driven console
- Trap handling is diagnostic and fatal, not yet recoverable
- No timer or external interrupt controller configuration
- No memory management or virtual memory
- No scheduler or multitasking
- No filesystem or storage drivers
- No user space
- No hardware support beyond the current QEMU-oriented platform setup

Ink Kernel is an early-stage learning and experimentation project, not a complete operating system.

## Disclaimer — use at your own risk

Ink Kernel is experimental software supplied **“AS IS” and without warranty of any kind**, to the maximum extent permitted by applicable law. It may contain bugs, incomplete features, or unsafe behavior. It is not intended for production, safety-critical, or mission-critical use.

You are responsible for reviewing, testing, and deciding whether to use this software. Run it in an isolated emulator or disposable test environment first, keep backups, and understand the code before trying it on physical hardware.

To the maximum extent permitted by applicable law, the creator and contributors disclaim responsibility for loss or damage arising from use of, inability to use, modification of, or reliance on this project, including data loss, device damage, service interruption, or security problems. This notice does not exclude or limit any liability or rights that cannot legally be excluded or limited.

## License

GNU Affero General Public License v3.0. See [LICENSE](LICENSE).
