# ARM_COMPATIBILITY

The reference device class is ARM Cortex-M (Ambiq Apollo5 / AP510). GAE targets
that class directly.

## What was built and run for ARM
1. **Bare-metal Cortex-M4 static library** `libgrandma_arabic-armcm4.a`
   (`arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -ffreestanding -Os`). Links clean,
   no libc dependency in the core (a local `streq` replaces `strcmp`).
2. **Bare-metal firmware-style image** `gae_firmware_demo.elf` + `.bin`:
   minimal vector table + reset handler (`arm_target/startup.c`) and a demo
   that shapes "مرحبا" into RAM. Linker script `arm_target/link.ld`
   (FLASH @ 0x08000000, RAM @ 0x20000000). Vector table verified correct.
3. **Hosted ARM test binary** `gae_tests_arm` (armv7, hard-float): the full
   33-check suite, executed under `qemu-arm-static` → **33/33 pass on ARM**.

## Portability properties
- **C99, freestanding-friendly:** core includes only `<stdint.h>`/`<stddef.h>`.
- **No heap, no recursion**, no VLAs; fixed, bounded working set.
- **Endian-neutral:** operates on `uint32_t` code points, not raw byte layout.
- **No FPU use** in the core (integer only) — runs on M0/M0+/M3/M4/M7/M33.
- **Thumb-2 clean** at `-Os`; `--gc-sections` drops unused managers.

## Cortex-M variants
Built for `cortex-m4`. For other cores change `-mcpu` (e.g. `cortex-m0plus`,
`cortex-m33`). No source change required. FPU flags are irrelevant to the core.

## Not done here (honest scope)
- Not run on physical Apollo5 silicon (no board in this environment); qemu is
  instruction-accurate, not cycle-accurate or peripheral-accurate.
- No IAR project file is shipped; the code is ISO C99 and builds with IAR,
  armclang or arm-none-eabi unchanged. See INTEGRATION_REQUIREMENTS.md.
