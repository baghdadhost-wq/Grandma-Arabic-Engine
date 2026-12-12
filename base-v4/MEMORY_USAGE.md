# MEMORY_USAGE — v4.0.0

Sizes of structures are for the Cortex-M55 build. All figures are **measured** from builds in this work unless marked *estimated*.
Target build: `arm-none-eabi-gcc 13.2 -mcpu=cortex-m55 -mthumb -mfloat-abi=hard -Os`, function/data sections, `--gc-sections`.
Device memory model (from G2-Hardware-Bench notes, **not measured on a device**): ITCM 256 KB, DTCM 512 KB, SRAM 3 MB,
MRAM 3.75 MB. The emulated M55 link script caps every region to these sizes.

## Flash (read-only) per module, Cortex-M55 -Os (reports/v4/m55_size_per_module.txt)
| Module | text B | bss B | Note |
|---|---|---|---|
| gae_ucd (Unicode 15.1 property tables + lookups) | 45,031 | 0 | bidi class, joining, line/grapheme/word break, brackets, mirroring |
| gae_i18n | 3,251 | 0 | languages, strings, notifications, date/time |
| gae_layout | 2,552 | 0 | |
| gae_breaks (UAX #14/#29) | 2,546 | 0 | |
| gae_bidi (UAX #9) | 2,466 | 0 | |
| gae_engine (shaping, emit) | 1,800 | 0 | |
| gae_render | 1,208 | 0 | |
| gae_legacy (v3 API on v4) | 888 | 0 | |
| gae_utf8 | 710 | 0 | |
| gae_lang / gae_font / gae_resource (v3 modules, kept) | 914 | 892 | v3 module globals, legacy API only |
| gae_bfont, gae_compat | 486 | 0 | |
| **Total engine** | **61,852** | **892** | v3 total: 4,494 text + 892 bss (v3 had partial BiDi, no breaks/fonts/layout) |

## Fonts (read-only, link only the sizes you use) — reports/v4/m55_size_fonts.txt
| Size | Arabic (234 glyphs) | Latin (221 glyphs) | Pair |
|---|---|---|---|
| 16 px | 17,977 | 14,126 | 32,103 |
| 20 px | 24,698 | 18,536 | 43,234 |
| 24 px | 33,542 | 24,458 | 58,000 |
| 32 px | 55,863 | 41,851 | 97,714 |
| all eight | | | 231,051 |
4-bit coverage bitmaps; glyph table 16 B per glyph. With `--gc-sections` unused sizes cost nothing.

## RAM
| Item | Bytes | Owner |
|---|---|---|
| `gae_engine_t` | 52 | caller (stack or static) |
| engine arena | 904 + 14 per code point → 4,488 (256 cps), 15,240 (1,024 cps) | caller |
| `gae_ctx_t` (v3-style context API) | 8,128 on M55, 8,176 on 64-bit desktop (v3: 10,240) | caller |
| `gae_layout_t` + `gae_line_t` | 44 + 20 (on the caller's stack) | caller |
| `gae_fontset_t`, `gae_surface_t` | 24 each | caller |
| `gae_langreg_t` (8 languages) | 356 | caller |
| `gae_notifq_t` (8 entries of 356 B) | 2,860 | caller |
| heap | **0** (GAE never calls malloc) | — |
| module globals | 0 in the v4 API; 892 B bss in the kept v3 modules | — |
| framebuffer 576×288, 4-bit | 82,944 | application (SRAM) |
| framebuffer 576×288, 8-bit (LVGL L8 demo) | 165,888 (+ 165,888 copy for the CRC check) | application |
| LVGL heap in the demo | max 10,036 B used of 48 KB on M55 (15,224 B on 64-bit desktop) | LVGL |

## Whole programs on the emulated Cortex-M55 (linker --print-memory-usage)
| Image | ITCM | MRAM | DTCM | SRAM |
|---|---|---|---|---|
| grandma_arabic_demo | 35,500 B (13.5 %) | 152,072 B (3.9 %) | 55,256 B (10.5 %) | 81 KB (2.6 %) |
| grandma_arabic_lvgl_demo (with LVGL 9.3) | 230,180 B (87.8 %) | 300,408 B (7.6 %) | 137,728 B (26.3 %) | 331,840 B (10.5 %) |
DTCM includes the 16 KB stack and 16 KB newlib heap reservations. In the LVGL image all LVGL code is placed in ITCM by the
demo link script; on a real product LVGL belongs to the firmware and its placement is the integrator's choice.
Measured newlib heap use (stdio only): 1,264 B. GAE heap: 0.

## Total runtime memory for a typical use (measured on M55)
One engine for 1,024 code points (15,240 B) + stack for the deepest v4 call path (≤ 516 B static bound, see
MEMORY_USAGE_STACK.md) + the caller's framebuffer. Nothing else is allocated at run time.

## v3 vs v4
| | v3.0.0 | v4.0.0 |
|---|---|---|
| per-call context | 10,240 B | 8,128 B on M55 (ctx API) or 904 + 14 B/cp (arena) |
| worst stack, `gae_process_utf8` | 10,392 B static / 10,328 B measured | 4,820 B / 4,732 B |
| worst stack, v4 API | — | 516 B static |
| heap | 0 | 0 |
| leaks | — | 0 (Valgrind) |
