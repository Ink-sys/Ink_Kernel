# Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
# Licensed under the GNU Affero General Public License v3.0; see LICENSE.

CC = riscv64-unknown-elf-gcc

CFLAGS = -nostdlib -Wall -Wextra -mcmodel=medany -march=rv64imac_zicsr -mabi=lp64 -ffreestanding -fno-builtin
LDFLAGS = -T arch/riscv/linker.ld -Wl,--build-id=none
SMODE_CFLAGS = $(CFLAGS) -march=rv64imac_zicsr_zicntr -msmall-data-limit=0 -mno-relax
SMODE_LDFLAGS = -T arch/riscv/smode_linker.ld -Wl,--build-id=none -Wl,--no-relax

SRC = arch/riscv/start.S arch/riscv/trap.S kernel/kmain.c kernel/platform.c kernel/physmem.c kernel/log.c kernel/panic.c kernel/trap.c kernel/timer.c io/uart.c io/console.c io/cli.c

OUT = build/ink.elf
SMODE_SRC = arch/riscv/smode_start.S arch/riscv/smode_trap.S arch/riscv/smode_regtest.S kernel/smode_main.c kernel/smode_sync.c kernel/smode_physmem.c kernel/log.c io/uart.c
SMODE_OUT = build/ink-smode.elf

.PHONY: all smode clean

all:
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(OUT)

smode:
	mkdir -p build
	$(CC) $(SMODE_CFLAGS) $(SMODE_SRC) $(SMODE_LDFLAGS) -o $(SMODE_OUT)

clean:
	rm -rf build
