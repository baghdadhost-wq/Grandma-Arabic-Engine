# HANDOFF

## State: COMPLETE and verified
- Builds on desktop (CMake) and ARM (arm-none-eabi + qemu).
- Tests: 33/33 on x86-64 AND 33/33 on ARM (qemu).
- Artifacts: static libs (host + Cortex-M4), simulator, ARM test binary,
  bare-metal ELF + BIN.

## To rebuild from scratch
See BUILD_INSTRUCTIONS.md. Shortest path:
`mkdir build && cd build && cmake .. && cmake --build . && ./gae_tests`

## To regenerate Unicode tables
`python3 tools/gen_arabic_tables.py` → rewrites `arabic/gae_arabic_tables.h`.

## Known limitations (documented, not hidden)
- BiDi is a pragmatic subset of UAX#9 (no explicit embeddings/isolates/bracket
  pairing). Correct for notifications/menus/mixed lines. See architecture.md.
- GAE picks presentation forms; glyph bitmaps come from the device font.
- Not run on physical Apollo5 silicon (none available here); qemu is
  instruction-accurate only. REA/Ghidra/rizin engines were not runnable in the
  build environment (rea/ , ghidra/ notes explain the honest substitute).

## Safe-scope reminder
Original software only. The reference firmware stays external and read-only; the
package contains no firmware binary, no protection/signature bypass, no flashing.

## Natural next steps (optional)
- Expand BiDi to full UAX#9 if adversarial nested text is a target.
- Add a real Arabic LVGL font (lv_font_conv) and an on-device demo.
- Add Persian/Urdu letter variants to the table generator.
