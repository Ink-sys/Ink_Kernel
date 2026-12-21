# Copyright (c) 2026 Abhay Pratap Singh Sengar. All rights reserved.
# Licensed under the GNU Affero General Public License v3.0; see LICENSE.

CC = riscv64-unknown-elf-gcc

# Zicsr is required for machine-mode CSR instructions (mtvec, mcause, mepc, mtval).
CFLAGS = -nostdlib -Wall -Wextra -mcmodel=medany -march=rv64imac_zicsr -mabi=lp64 -ffreestanding -fno-builtin
LDFLAGS = -T arch/riscv/linker.ld -Wl,--build-id=none

SRC = arch/riscv/start.S arch/riscv/trap.S kernel/kmain.c kernel/log.c kernel/panic.c kernel/trap.c io/uart.c io/cli.c

OUT = build/ink.elf

.PHONY: all clean

all:
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(OUT)

clean:
	rm -rf build
