# REA_NOTES (v4 status)

REA was not run in v4: the firmware image could not be downloaded (HTTP 403), so there was no input for it. The v3 conclusions below were not re-checked against the firmware in v4.

---
_The text below is the v3 note, kept unchanged; v3 documents it refers to are in ../history/v3/._

# REA_NOTES — using REA to study interface compatibility

REA (https://github.com/morluto/rea) is an RE orchestration tool. Its heavy
engines (unblob, rizin, Ghidra/IDA) were **not available to run** in this build
environment, so REA's `extract-firmware` / `execute-rizin-command` paths could
not be exercised here. This is stated plainly rather than faked.

## What was done instead (to the same end)
Interface-compatibility study was done with tooling that *was* available:
- Thumb-2 disassembly via `llvm-mc` (the ARM-capable path here; `objdump` in this
  build lacks ARM).
- Container parsing, entropy/CRC analysis and vector-table recovery in Python.

## Interface-compatibility conclusions used by GAE
- The reference UI draws text through LVGL 9.3 + a custom renderer; text enters
  as encoded strings, so a layer that emits **visual-order Presentation-Forms**
  strings slots in above the renderer without touching it.
- Font handling is per-glyph bitmap based → GAE must select Unicode presentation
  forms (it does) and leave glyph bitmaps to the font (it does).
- No shaping/bidi is assumed in the reference text path → GAE provides both and
  asks LVGL to leave text as-is (`LV_USE_BIDI 0`).

## If REA engines are installed later
To reproduce a REA-driven pass, install one engine and re-run:
- rizin: `rizin -v` then REA `execute-rizin-command`.
- unblob: set `REA_UNBLOB_COMMAND` then REA `extract-firmware`.
GAE's design does not depend on that pass; it only documents differences, which
are captured in LVGL_COMPATIBILITY.md and ARM_COMPATIBILITY.md.
