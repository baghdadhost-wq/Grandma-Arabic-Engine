# PROGRESS — Grandma Arabic Engine v4.0

Status: **v4.0.0 complete on desktop, ARM Linux (QEMU user) and emulated
Cortex-M55 (QEMU mps3-an547 and Renode 1.17.0, both limited to the G2 memory
sizes).** Not tested on a real G2 (see REMAINING_TASKS.md). Every number below was produced by a run in this
work; nothing is copied from v3 documents.

## Stage 1 — v3 baseline (done)
- Source: github.com/baghdadhost-wq/G2-2 @ 6c17d4c, cloned read-only, never pushed to.
- v3 rebuilt and its tests re-run: 33/33 basic, 20/20 edge, threads, ctx (ctx = 10,240 B), realfont: pass; ASan/UBSan clean.
- Review of the ten notes left on v3 (result of checking each one):
  | # | Note | Finding | v4 |
  |---|---|---|---|
  | 1 | Pillow mirrored Arabic | v3 screenshots were drawn by Pillow+libraqm, which re-shaped engine output | screenshots now come from real LVGL 9.3 drawing GAE glyphs; no Pillow in the path |
  | 2 | double BiDi | risk when the UI library also reorders | LV_USE_BIDI 0 and LV_USE_ARABIC_PERSIAN_CHARS 0; GAE object draws glyphs itself; labels forced LTR |
  | 3 | old APIs in gae_lvgl.c | v3 glue had an off-by-one (`buf[ol]=0` with ol==cap) and no font integration | fixed; new `lv_font_t` adapter and text object built against LVGL 9.3.0 without warnings |
  | 4 | big stack Context | confirmed: v3 `gae_process_utf8` worst path 10,392 B (static), 10,328 B measured on M55 | v4 API ≤ 516 B; legacy wrapper 4,820 B static / 4,732 B measured |
  | 5 | Context 10,240 B | confirmed | `gae_ctx_t` 8,128 B on M55 (8,176 B on 64-bit desktop); v4 arena 904 + 14 B per code point |
  | 6 | no ARM lib/ELF/BIN | confirmed (v3 had a Cortex-M4 build only) | M55 `libgrandma_arabic.a`, `grandma_arabic_demo.elf/.bin`, `grandma_arabic_lvgl_demo.elf/.bin` |
  | 7 | UAX #9 incomplete | confirmed (no explicit/isolates/N0) | full UAX #9, 100 % of both official test files |
  | 8 | Apollo5 compatibility unproven | still true for real silicon | Cortex-M55 ISA proven in emulation with G2 memory sizes; device not tested |
  | 9 | long-text tests incomplete | confirmed | 4 KB text, chunked paragraphs, scrolling, teleprompter, emergency breaks tested |
  | 10 | memory measured as BSS only | confirmed | flash, RAM, stack (static + measured), heap, arena, fonts, framebuffer all measured |
- Blocked: www.unicode.org and cdn.evenreal.co return HTTP 403 through this work's network proxy. UCD 15.1 taken from Ubuntu's
  `unicode-data` package (official Unicode files, repackaged). Firmware 2.5.0.14 could not be downloaded, so its SHA-256 was not
  re-checked and it was not studied in v4.

## Stage 2 — Unicode core (done)
UTF-8 strict/lossy; UCD tables generated from Unicode 15.1 (`tools/gen_ucd_tables.py`); full UAX #9; UAX #14 and UAX #29;
shaping with lam-alef and marks. Official tests 100 % (TEST_RESULTS.md).

## Stage 3 — fonts, layout, renderer (done)
Noto Sans Arabic + Noto Sans (OFL) rasterised by `tools/gen_font.py` (FreeType) into 4-bit bitmap fonts 16/20/24/32 px.
Pixel layout with per-line BiDi, mark stacking, alignment, emergency breaks, chunking; L8/L4/L1 renderer with clipping.

## Stage 4 — i18n and v3 compatibility (done)
Language registry (add never replaces), CRC save/load, string tables, notification queue, date/time formats (Iraqi and MSA
month names, English, 12/24 h). v3 public API kept and routed through the v4 engine; v3 bugs fixed.

## Stage 5 — LVGL 9.3 (done)
`lv_font_t` adapter + GAE text object; standalone demo with 10 screens / 13 frames; real screenshots in `screenshots/v4/`.
The same demo runs bare-metal on the emulated Cortex-M55 and produces identical frames (CRC-32 of all 13 frames equal).

## Stage 6 — targets and measurements (done)
- Desktop x86-64: 12/12 ctest suites pass; ASan+UBSan 12/12; Valgrind 0 errors 0 leaks; TSan 0 warnings; cppcheck clean.
- ARM Linux (arm-linux-gnueabihf, qemu-arm): 12/12.
- Cortex-M55 bare metal (QEMU mps3-an547, memory capped to G2 sizes): demo self-test 21/21 identical to host; unit tests
  86 + 46 + 135 checks pass; all five official Unicode test files pass on the target.
- Rendering sped up ~40 % (memset clear, fast glyph path); v4 vs v3 on M55: 26 % fewer instructions, 54 % less stack.
- Static stack analysis from GCC call graphs (`tools/stack_worstcase.py`).
- Renode 1.17.0 (official release from github.com/renode/renode, same version the reference bench uses) with a generic
  Cortex-M55 board limited to the G2 sizes: demo, unit tests and LVGL demo pass; LVGL frames identical to desktop.

## Stage 7 — documents and package (done)
17 documents; `Grandma-Arabic-Engine-v4.0.zip` built, extracted into a new folder, rebuilt and re-tested (see TEST_RESULTS.md,
section "Clean-package verification").
