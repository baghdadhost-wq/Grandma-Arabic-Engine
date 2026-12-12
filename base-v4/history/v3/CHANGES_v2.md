# CHANGES — v2.0 (independent review fixes)

v1.0 is kept unchanged (Grandma-Arabic-Engine-v1.0.zip). v2.0 adds fixes for the
issues raised in the independent review, with a regression test for each.

| # | Reported issue | Fix | Test |
|---|----------------|-----|------|
| 1 | "%85" shown instead of "85%" | UAX#9 **W5-lite**: an ET run (`% # $`) adjacent to a number joins the number and stays LTR with it | test_edge: "percent stays after 85" |
| 2 | Brackets reversed around English words | UAX#9 **L4** glyph mirroring: a bracket resolved to an odd (RTL) level is drawn mirrored, so a pair carried across an LTR island reads `(Hello)` | test_edge: "brackets around English NOT flipped" |
| 3 | Harakat detaching from letters on reorder | **Cluster-aware reorder**: a base + its following transparent marks move as one unit and keep internal order | test_edge: "harakat follow a base letter" |
| 4 | Fixed glyph metrics instead of real font | Font manager already supports a per-glyph metrics table; added a test proving per-glyph advances override the default | test_edge: "font metrics are per-glyph, not constant" |
| 5 | Text-buffer bounds not checked | Verified every wrapper returns `GAE_E_BUFFER`/`GAE_E_RANGE` on overflow; added explicit bounds tests | test_edge: "tiny out buffer -> E_BUFFER", "over-long text rejected" |
| 6 | Multitasking safety | Convenience wrappers made **reentrant** (scratch moved from `static` to stack); added an 8-thread concurrency test | test_threads: 8×20000 concurrent, 0 mismatches |

## Also in v2.0
- New public API names: `arabic_init/detect/shape/bidi/measure/wrap/render/deinit`
  (`include/grandma_arabic.h`, `src/gae_compat.c`) over the existing core.
- Added required sentences: "الأستاذ مصطفى علي عبدالكريم",
  "التاريخ 2026/12/12 والوقت 07:30 AM", "السلام عليكم ورحمة الله وبركاته",
  "وزارة التعليم العالي والبحث العلمي".
- Real GUI screenshots (Pillow + system font, per the embedded draw model):
  `screenshots/test_sentences_desktop.png`, `screenshots/v2_fixes_desktop.png`.
- Reentrancy dropped ARM `.bss` from ~7.5 KB to ~0.9 KB; reorder stack kept small
  with uint16 cluster arrays. Code ~4.1 KB .text.
