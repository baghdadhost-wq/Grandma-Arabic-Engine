# REFERENCE_NOTES — the studied device class (read-only)

GAE was made **compatible** with a class of device by studying public /
observable characteristics of a reference firmware. That firmware is a
**read-only study target** and is **deliberately not included** in this package.

## Observed reference environment
- SoC class: ARM Cortex-M (Ambiq Apollo5 / AP510).
- UI stack: LVGL 9.3 with a custom Ambiq rendering path.
- Toolchain: IAR Embedded Workbench.
- Embedded font management (per-glyph bitmap fonts).

## How this shaped GAE's design
- Target Cortex-M, C99, no heap, tiny RAM footprint (see MEMORY_USAGE.md).
- Output Presentation Forms-B so an existing bitmap-font pipeline can draw Arabic
  with no renderer change.
- Provide an LVGL 9.3 adapter and document the one required setting
  (`LV_USE_BIDI 0`) and the font glyph range.

## What GAE does NOT do (policy + scope)
- Does not include, redistribute, decrypt, patch, re-sign or flash any device
  firmware.
- Does not defeat any protection or signature.
- All analysis used to inform compatibility was static/observational and is
  summarised in `analysis/ANALYSIS_NOTES.md`. The engine itself is original,
  clean-room code and shares no code with any device firmware.

Earlier, separate static-analysis reports produced in this project
(NEWTON / EVENOTA) remain the user's own files in the project Library; they are
not bundled into this engine distribution.
