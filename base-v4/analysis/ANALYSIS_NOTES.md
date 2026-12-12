# ANALYSIS_NOTES — static study that informed compatibility

Only observations relevant to **GAE's design** are kept here. No firmware binary
is included. These are summaries; the full earlier reports are the user's own
files in the project Library.

## Reference class characteristics used
- ARM Cortex-M (Apollo5/AP510), Thumb-2 code, vector-table based boot.
- LVGL 9.3 UI, custom Ambiq renderer, embedded bitmap fonts, IAR toolchain.

## Consequences for GAE (all honoured in code)
1. Integer-only, no-heap, tiny-RAM core  → fits Cortex-M.
2. Emit Unicode Presentation-Forms-B      → works with bitmap-font pipelines.
3. Provide shaping + bidi in the library   → renderer needs no change.
4. Keep every language, add Arabic         → language manager enforces it.

## Methods (available tooling only; stated honestly)
- Thumb-2 disassembly: `llvm-mc --disassemble --triple=thumbv7em-none-eabi`.
- Container/entropy/CRC/vector-table work: Python.
- REA / Ghidra / rizin engines: not runnable here (see rea/, ghidra/ notes).

## Boundary
Static, read-only study only. No modification, decryption, re-signing or
flashing of any device firmware was done or is enabled by this package.
