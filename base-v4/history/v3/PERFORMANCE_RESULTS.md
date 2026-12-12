# PERFORMANCE_RESULTS

Categories are labelled so measured and estimated figures are never confused.

## Measured — code/RAM (arm-none-eabi, Cortex-M4, -Os), v2.0
- Core `.text`: ~4.1 KB (adds W5/L4/cluster-reorder/compat over v1's 3.5 KB).
- Core `.bss`: ~0.9 KB (down from ~7.5 KB — wrappers are now reentrant;
  remaining bss is the language registry + string table).
- Heap: **0** (verified: no malloc/free/calloc/realloc/sbrk in the core).
- Stack: reorder uses uint16 cluster arrays; wrapper scratch is on the stack and
  scales with `GAE_MAX_CPS` (512 default). Lower it, or use the low-level API, to
  shrink stack. Exact on-target stack should be measured with your toolchain's
  stack analyzer.
- Bare-metal demo image: ~2.5 KB flash, vector table verified.

## Measured — tests
- Desktop (x86-64): main 33/33, edge 20/20, threads 8×20000 = 0 mismatches.
- ARM (qemu): main 33/33, edge 20/20.

## Measured — timing (indicative, NOT cycle-accurate)
- 58-cp mixed line, `gae_process_utf8`: x86-64 ~3.5 µs; ARM-qemu ~22.6 µs/call.
- qemu time is emulated, not real silicon.

## Requires real hardware (not measured here)
- Flash/MRAM/RAM usage on the actual G2, CPU cycles, rendering time to the real
  display, framebuffer usage, font storage on device, startup time. These need a
  board; do not treat emulator/host time as device time.

## Before vs after the Arabic engine
Delta is the figures above (the engine adds ~4 KB flash + ~0.9 KB bss + tunable
stack). On-device before/after must be captured on the bench/board.
