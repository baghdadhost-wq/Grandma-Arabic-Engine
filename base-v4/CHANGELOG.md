# CHANGELOG

## 4.0.0 — 2026-12-12
Built on v3.0.0 (github.com/baghdadhost-wq/G2-2 @ 6c17d4c). Nothing of v3 was removed: v3 sources are kept in
`legacy/v3_src/`, v3 documents in `history/v3/`, and the v3 public API still works (now on the v4 engine).

### New
- Unicode 15.1 property tables generated from the official UCD (`src/gae_ucd_data.h`, `tools/gen_ucd_tables.py`).
- Strict and lossy UTF-8 decoders.
- Full UAX #9 BiDi (explicit embeddings/overrides, isolates, bracket pairs N0, L1, L2, mirroring), plus the HL1
  majority tailoring `GAE_DIR_AUTO_MAJORITY`.
- UAX #14 line breaking and UAX #29 grapheme/word boundaries.
- Engine with a caller-owned arena (`gae_engine_t`, `GAE_ENGINE_BYTES`), no heap, no mutable globals.
- Shaping from ArabicShaping.txt joining types; lam-alef ligatures; optional Allah ligature; ZWJ/ZWNJ; marks.
- Digit styles: keep, Arabic-Indic, Persian, Western.
- Bitmap fonts from Noto Sans Arabic + Noto Sans (OFL), 16/20/24/32 px, 4-bit; font sets with fallback.
- Pixel layout: per-line BiDi, wrapping, alignment, mark stacking, emergency breaks, chunking, scrolling.
- Renderer for L8/L4/L1 surfaces with clipping.
- i18n: language registry (add never replaces), CRC save/load, string tables with fallback, notification queue,
  Arabic (Iraqi and MSA month names) and English date/time.
- LVGL 9.3: `lv_font_t` adapter and GAE text object; standalone demo with 10 screens and real screenshots.
- Cortex-M55 target: startup with MSPLIM, G2-sized link script, demo/self-test, on-target unit and conformance tests,
  LVGL demo on M55; Renode 1.17 board and runner; ARM Linux toolchain file.
- Tools: `build_all.sh`, `build_m55.sh`, `run_m55.sh`, `run_renode.sh`, `bench_v3v4.sh`, `stack_worstcase.py`,
  `gen_font.py`, `gen_ucd_tables.py`.
- Tests: test_v4_core (86), test_v4_layout (135), test_v4_i18n (46), test_v4_threads (15), example_integration,
  official Unicode conformance runners.

- Cortex-M55 raw images split per load region (`.bin` for ITCM, `_mram.bin` for MRAM) plus `.hex`, checked
  against the ELF on QEMU.

### Fixed (v3 bugs)
- UTF-8 decoder accepted overlong forms, surrogates and code points above U+10FFFF; now rejected (strict) or replaced
  with U+FFFD (lossy).
- `gae_lvgl_set_label` and `lvgl-render/render_lvgl.c` wrote `buf[ol] = 0` with `ol == cap` (one byte past the
  buffer); `simulator/gae_sim.c` had the same and did not reset the output length on error.
- `gae_process_utf8` needed about 10 KB of stack (10,392 B static worst case on M55); now 4,820 B, and the v4 API ≤ 516 B.
- BiDi lacked explicit embeddings, isolates and bracket pairing; levels of Arabic numbers were wrong in some cases.
- Wrapping counted code points, not pixels.
- The ARM build targeted Cortex-M4; the G2 CPU is a Cortex-M55.
- `gae_bidi_resolve` dereferenced the engine before its NULL check (found by cppcheck).

### Changed behaviour (documented)
- `85%` inside Arabic text now follows UAX #9 and shows `%85`; `07:30 AM` shows `AM 07:30` (TEST_RESULTS.md). Two
  v3 edge-test expectations were updated with comments.
- `gae_version()` returns "4.0.0".
- Invalid UTF-8 passed to the v3 API now returns `GAE_E_UTF8` instead of being accepted.

### Performance
- Rendering: memset clear, fast glyph path, cached mark tests: −42 % instructions for the 14 sentences on M55.
- v3 vs v4 `gae_process_utf8` on M55: −26 % instructions, −54 % stack.

## 3.0.0
See `history/v3/CHANGES_v3.md` (and `CHANGES_v2.md`).
