/* Grandma Arabic Engine v4 - Cortex-M55 link script for QEMU mps3-an547,
 * sized to the Even Realities G2 (Apollo510B) memory map documented in
 * G2-Hardware-Bench (model, not measured on a device):
 *   ITCM 256 KB, DTCM 512 KB, system SRAM 3 MB, MRAM 3.75 MB.
 * QEMU's AN547 has more memory in most regions (ITCM 512K, SRAM 4M, QSPI 8M);
 * every region below is capped at the device size so the linker fails if the
 * image would not fit the real device. Addresses are QEMU's, not the device's. */
MEMORY {
  ITCM (rx)  : ORIGIN = 0x00000000, LENGTH = 256K   /* device ITCM            */
  MRAM (rx)  : ORIGIN = 0x28000000, LENGTH = 3840K  /* device MRAM (QEMU QSPI) */
  DTCM (rwx) : ORIGIN = 0x20000000, LENGTH = 512K   /* device DTCM            */
  SRAM (rwx) : ORIGIN = 0x21000000, LENGTH = 3M     /* device system SRAM      */
}
STACK_SIZE = DEFINED(STACK_SIZE) ? STACK_SIZE : 16K;
HEAP_SIZE  = DEFINED(HEAP_SIZE)  ? HEAP_SIZE  : 16K;   /* newlib stdio only; GAE uses none */
ENTRY(Reset_Handler)
SECTIONS {
  .isr_vector : { KEEP(*(.isr_vector)) } > ITCM
  .text : { *(.text*) KEEP(*(.init)) KEEP(*(.fini)) } > ITCM
  .ARM.exidx : { *(.ARM.exidx*) } > ITCM
  .rodata : { *(.rodata*) . = ALIGN(8); } > MRAM
  .init_array : { PROVIDE_HIDDEN(__init_array_start = .); KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) PROVIDE_HIDDEN(__init_array_end = .); } > MRAM
  .fini_array : { PROVIDE_HIDDEN(__fini_array_start = .); KEEP(*(.fini_array*)) PROVIDE_HIDDEN(__fini_array_end = .); } > MRAM
  _sidata = LOADADDR(.data);
  .data : { . = ALIGN(8); _sdata = .; *(.data*) . = ALIGN(8); _edata = .; } > DTCM AT > MRAM
  .bss (NOLOAD) : { . = ALIGN(8); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(8); _ebss = .; } > DTCM
  .heap (NOLOAD) : { . = ALIGN(8); end = .; _end = .; __heap_start = .; . += HEAP_SIZE; __heap_limit = .; } > DTCM
  .stack (NOLOAD) : { . = ALIGN(8); __stack_limit = .; . += STACK_SIZE; . = ALIGN(8); __stack_top = .; } > DTCM
  .sram (NOLOAD) : { . = ALIGN(8); *(.sram*) . = ALIGN(8); __sram_end = .; } > SRAM
}
