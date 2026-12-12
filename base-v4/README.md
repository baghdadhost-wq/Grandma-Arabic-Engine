# Grandma Arabic Engine (GAE) v4.0.0

An independent, clean-room C99 library that adds **Arabic as an extra language**
to small embedded UIs (target class: Even Realities G2, model S200, Ambiq
Apollo5-family Cortex-M55 + LVGL 9.3). It never replaces the languages a device
already has; it adds Arabic beside them, and Arabic text works while the UI
language stays English.

Everything is processed **at run time** from Unicode text: no pre-rendered
sentence images.

> **ملخص بالعربية:** محرك نصوص عربي مستقل بلغة C99 للأجهزة المدمجة. يضيف
> العربية لغة إضافية دون حذف أي لغة، ويعالج النص وقت التشغيل: التشكيل
> السياقي، لام ألف، الحركات، ثنائية الاتجاه كاملة حسب UAX #9، وكسر الأسطر حسب
> UAX #14 و UAX #29، ثم يرسم النص بخطوط Noto المفتوحة الترخيص. اختُبر على
> الحاسوب، وعلى ARM Linux، وعلى معالج Cortex-M55 محاكى في QEMU بذاكرة لا تتجاوز
> ذاكرة الجهاز. لم يُختبر على النظارة الحقيقية، ولم يُفلَّش أي جهاز.

## What is in v4
| Area | v4 |
|---|---|
| UTF-8 | strict decoder (rejects overlong, surrogates, > U+10FFFF) and lossy decoder (maximal-subpart U+FFFD) |
| BiDi | full UAX #9 (X1–X10, W1–W7, N0/BD16 brackets, N1–N2, I1–I2, L1, L2, mirroring); 100 % of BidiTest.txt and BidiCharacterTest.txt (Unicode 15.1) |
| Line / grapheme / word breaks | UAX #14 and UAX #29, 100 % of the official test files |
| Shaping | joining types from ArabicShaping.txt, isolated/initial/medial/final forms, lam-alef ligatures, optional Allah ligature, combining marks (harakat, tanween, shadda, dagger alef), ZWJ/ZWNJ |
| Digits | keep, Arabic-Indic, Persian, Western |
| Fonts | Noto Sans Arabic + Noto Sans (SIL OFL 1.1), 4-bit bitmap fonts at 16/20/24/32 px with real advances and ink boxes, font fallback chain |
| Layout | pixel-width wrapping on UAX #14 opportunities, per-line BiDi, alignment (start/end/center/left/right), mark stacking above/below the base, emergency break for words wider than the box, long text in chunks, scrolling |
| Rendering | L8 / L4 / L1 surfaces with clipping (576×288 4-bit matches the G2 canvas model) |
| i18n | language registry (adding never replaces), CRC-protected save/load blob, string tables with fallback, notification queue, Arabic/English date and time formats |
| LVGL 9.3 | `lv_font_t` adapter (stock labels can show Arabic) and a GAE text object drawn with `lv_draw_letter` (multi-line, scroll, highlighted line for the teleprompter) |
| Memory | no heap; caller-owned arena `GAE_ENGINE_BYTES(n) = 904 + 14·n`; no mutable globals in the v4 API (thread-safe by design) |
| v3 API | kept (`gae.h`, `grandma_arabic.h`, `gae_lang.h`, `gae_font.h`, …) and now backed by the v4 engine |

## Quick start
```c
#include "grandma_arabic.h"
#include "gae_fonts.h"
static uint8_t arena[GAE_ENGINE_BYTES(512)];
gae_engine_t e;  gae_engine_init(&e, arena, sizeof arena);
char vis[1024]; size_t n;
gae_engine_visual_utf8(&e, "مرحبا Hello 2026", 21, GAE_DIR_AUTO, 0,
                       GAE_DIGITS_KEEP, vis, sizeof vis, &n);   /* shaped, visual order */
```
Drawing on a surface, layout, LVGL: see `INTEGRATION_REQUIREMENTS.md`.

## Build
See `BUILD_INSTRUCTIONS.md`. Short form:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DGAE_UCD_DIR=/usr/share/unicode && cmake --build build && ctest --test-dir build
tools/build_m55.sh . build-m55          # Cortex-M55 libgrandma_arabic.a + grandma_arabic_demo.elf/.bin
```

## Where to read next
`MASTER_REQUIREMENTS.md` (status of every requested item), `HANDOFF.md`, `TASK_INDEX.md`,
`PROGRESS.md` (what was done), `TEST_RESULTS.md`, `MEMORY_USAGE.md`,
`PERFORMANCE_RESULTS.md`, `KNOWN_LIMITATIONS.md`, `HARDWARE_COMPATIBILITY.md`,
`REMAINING_TASKS.md`, `CHANGELOG.md`. v3 documents are kept unchanged in
`history/v3/`.

## Legal
GAE is original software. It does not contain, modify, repackage or redistribute
any device firmware or vendor code/assets, and it does not bypass signing or
protection. Fonts: Noto Sans Arabic and Noto Sans, SIL Open Font License 1.1
(`fonts/OFL.txt`). Unicode data files: Unicode License v3.
