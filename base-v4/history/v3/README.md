# Grandma Arabic Engine (GAE) v3.0.0

An **independent, clean-room** C library that adds full Arabic text support to
resource-constrained embedded devices: Unicode shaping (contextual forms),
lam-alef ligatures, diacritics (harakat), RTL layout and a pragmatic BiDi pass,
with mixed Arabic / English / numbers handled correctly.

GAE is **original software**. It does not modify, patch, decrypt, re-sign or
flash any device firmware. The reference device firmware is used only as a
read-only study target to make GAE *compatible* with that class of device; it is
**not** included in this distribution. See `reference/REFERENCE_NOTES.md`.

## Why
Many embedded UI stacks (e.g. LVGL on ARM Cortex-M) render Arabic poorly or not
at all. GAE produces a **visual-order, shaped** string that any such stack can
draw left-to-right with its own BiDi disabled, plus managers for languages,
fonts and string resources — all with **no dynamic allocation** in the core.

## Highlights (all verified — see TEST_RESULTS.md)
- Core code size on ARM Cortex-M4: **~3.5 KB .text**, **4 B .data**.
- **Zero heap use** in the core (verified: no malloc/free/sbrk symbols).
- Builds and passes **33/33** tests on both x86-64 and ARM (qemu).
- Ships a static library `libgrandma_arabic.a`, a desktop simulator, a hosted
  ARM test binary, and a bare-metal Cortex-M firmware-style ELF + BIN.

## Layout
```
include/      public API headers (gae.h, gae_lang.h, gae_font.h, gae_resource.h)
arabic/       generated Unicode tables (clean-room, from the Unicode Standard)
src/          engine: utf8, shaping, bidi, text API, lang/font/resource managers
lvgl/         independent LVGL 9.3 compatibility adapter (LVGL not vendored)
simulator/    desktop host shell (core itself is OS-independent)
tests/        smoke test, full suite, benchmark
tools/        gen_arabic_tables.py (regenerates arabic/ tables)
arm_target/   minimal Cortex-M startup + linker script for the firmware demo
documentation/ architecture + memory budget
build/        desktop build output   build-arm/ ARM build output
*.md          the compatibility / integration / build / test reports
```

## Quick start
```
mkdir build && cd build && cmake .. && cmake --build .
./gae_tests          # 33/33
./gae_sim "Hello مصطفى 85%"
```
See `BUILD_INSTRUCTIONS.md` for ARM builds and `INTEGRATION_REQUIREMENTS.md`
for putting GAE on a real device.

## License / provenance
Clean-room. The Arabic tables are derived from published Unicode data. No
third-party firmware, no LVGL sources, and no proprietary code are included.
