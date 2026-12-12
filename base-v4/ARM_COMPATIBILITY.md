# ARM_COMPATIBILITY — v4.0.0

| Target | Toolchain | Output | Tested on | Result |
|---|---|---|---|---|
| Cortex-M55 bare metal | arm-none-eabi-gcc 13.2.1, `toolchain-cortex-m55.cmake` (`-mcpu=cortex-m55 -mthumb -mfloat-abi=hard`) | `libgrandma_arabic.a`, `grandma_arabic_demo.elf/.bin`, `grandma_arabic_lvgl_demo.elf/.bin`, test images | QEMU 8.2.2 mps3-an547; Renode 1.17.0 | all pass (TEST_RESULTS.md) |
| ARM Linux (armv7 hard-float) | arm-linux-gnueabihf-gcc, `toolchain-arm-linux-gnueabihf.cmake` | `libgrandma_arabic.a`, all tests | qemu-arm user mode | 12/12 ctest suites |
| Cortex-M4 (v3 file, kept) | `toolchain-arm-none-eabi.cmake` | library | build only | kept for reference; the G2 CPU is an M55 |

## Notes
- Each Cortex-M55 program is delivered as `.elf`, `.bin` (ITCM image at 0x00000000), `_mram.bin` (MRAM image at
  0x28000000) and `.hex`. Loading the two `.bin` files in QEMU gives output identical to the ELF (checked by
  `tools/run_m55.sh` for both demos). These are emulator test images, not G2 firmware.
- No inline assembly or intrinsics in the library; the only assembly is in the M55 startup/timing code of the demo.
- No unaligned access tricks; all tables are `const` and go to flash/MRAM.
- `-fstack-usage` and `-fcallgraph-info=su` give the static stack figures (MEMORY_USAGE_STACK.md).
- Endianness: nothing depends on it; the language save blob is written and read byte by byte (CRC stored little-endian).
- The library does not need newlib beyond `memset`, `memcpy`, `strlen`; the demos use newlib-nano `printf`.
- Helium (MVE) is not used; it is a possible later optimisation for glyph blending (REMAINING_TASKS.md).
