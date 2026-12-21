CC = riscv64-unknown-elf-gcc

CFLAGS = -nostdlib -Wall -Wextra -mcmodel=medany -march=rv64imac -mabi=lp64 -ffreestanding -fno-builtin
LDFLAGS = -T arch/riscv/linker.ld -Wl,--build-id=none

SRC = arch/riscv/start.S kernel/kmain.c kernel/log.c kernel/panic.c io/uart.c io/cli.c

OUT = build/ink.elf

.PHONY: all clean

all:
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(OUT)

clean:
	rm -rf build
