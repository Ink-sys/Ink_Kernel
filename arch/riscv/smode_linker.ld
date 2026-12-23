/* Copyright (c) 2026 Abhay Pratap Singh Sengar.
 * Licensed under the GNU Affero General Public License v3.0; see LICENSE.
 */

OUTPUT_ARCH(riscv)
ENTRY(_start)

SECTIONS {
  /* QEMU virt loads the OpenSBI supervisor payload at this address. */
  . = 0x80200000;

  .text : ALIGN(4) {
    *(.text.init)
    *(.text*)
  }

  .rodata : ALIGN(8) {
    *(.rodata*)
  }

  .data : ALIGN(8) {
    __global_pointer$ = . + 0x800;
    *(.sdata*)
    *(.data*)
  }

  .bss : ALIGN(16) {
    __bss_start = .;
    *(.sbss*)
    *(.bss*)
    *(COMMON)
    . = ALIGN(16);
    __bss_end = .;
  }

  . = ALIGN(16);
  _stack_bottom = .;
  . += 0x4000;
  _stack_top = .;
  . = ALIGN(16);
  _kernel_end = .;
}
