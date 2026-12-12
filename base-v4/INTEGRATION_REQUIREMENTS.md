# INTEGRATION_REQUIREMENTS — adding Arabic to a device with GAE v4

## What the integrator provides
| Item | Size | Notes |
|---|---|---|
| Engine arena | `GAE_ENGINE_BYTES(n)` = 904 + 14·n bytes | n = longest paragraph in code points; longer paragraphs are laid out in chunks |
| `gae_engine_t` | 52 B | one per task/thread; never share one between tasks |
| Fonts | 32–98 KB per size pair (MEMORY_USAGE.md) | link only the sizes you use; or supply your own `gae_bfont_t` |
| Drawing target | an L8/L4/L1 buffer (`gae_surface_t`) or LVGL | GAE writes nowhere else |
| Stack | ≤ 516 B for the v4 API (plus your callbacks) | MEMORY_USAGE_STACK.md |
Nothing else: no heap, no OS, no files, no global state in the v4 API.

## Minimal use (no UI library)
```c
#include "grandma_arabic.h"
#include "gae_fonts.h"
#include <string.h>
static uint8_t arena[GAE_ENGINE_BYTES(1024)];
static uint8_t fb[576 * 288 / 2];                       /* 4-bit frame */
gae_engine_t e; gae_fontset_t fs; gae_surface_t s;
const gae_bfont_t *fonts[] = { &gae_font_ar_24, &gae_font_lat_24 };   /* first font that has the glyph wins */
gae_engine_init(&e, arena, sizeof arena);
gae_fontset_init(&fs, fonts, 2);
gae_surface_init(&s, fb, sizeof fb, GAE_PX_L4, 576, 288);
gae_surface_clear(&s, 0);
gae_layout_opts_t o = { GAE_DIR_AUTO_MAJORITY, GAE_ALIGN_START, GAE_DIGITS_KEEP, 0, 1, 560 };
const char *t = "لديك 15 رسالة جديدة من WhatsApp";
uint32_t lines;
long h = gae_text_box(&e, &fs, t, strlen(t), &o, &s, 8, 8, 272, 0 /*scroll*/, 15 /*ink*/, &lines);
```
`gae_text_box` wraps, aligns, clips to the box and returns the full text height (for scrollbars). For line-by-line control
use `gae_layout_begin` / `gae_layout_next` / `gae_layout_draw` (or `gae_layout_walk` with your own draw callback).
This example is compiled and run as `tests/v4/example_integration.c` (ctest `example_integration`).

## With LVGL 9.3
1. In `lv_conf.h`: `LV_USE_BIDI 0`, `LV_USE_ARABIC_PERSIAN_CHARS 0` (GAE does both).
2. For multi-line or scrolling Arabic: `gae_lv_text_create(parent, &state)` with a `gae_lv_text_t` that stays alive
   (engine, `gae_lv_font_t`, text, options). `gae_lv_text_set` changes the text; `gae_lv_text_scroll_to` scrolls;
   `highlight_line` marks the current teleprompter line.
3. For stock widgets: `gae_lv_font_init(&f, &fontset)` and use `&f.font` as the widget font; pass text through
   `gae_lvgl_set_label` (shaped + visual order, base direction LTR so LVGL does not reorder again).
4. If draw units run in other threads (`LV_USE_OS`), keep fonts and texts alive until the frame is flushed.

## Adding Arabic as a language (never replacing others)
```c
gae_langreg_t r; gae_langreg_init(&r);
gae_langreg_add(&r, "en", "English", GAE_DIR_LTR, GAE_DIGITS_KEEP);       /* existing languages first */
int ar = gae_langreg_add(&r, "ar", "العربية", GAE_DIR_RTL, GAE_DIGITS_KEEP); /* added, nothing removed */
gae_langreg_set_active(&r, (uint16_t)ar);
uint8_t blob[GAE_LANG_BLOB_BYTES]; size_t n; gae_langreg_save(&r, blob, sizeof blob, &n);  /* store anywhere */
```
`gae_langreg_load` checks a CRC and keeps the current state if the blob is damaged. Adding a code that exists returns its
id and changes nothing. Arabic text is processed the same way whatever language is active, so Arabic notifications show
correctly on an English UI.

## Dynamic content
- Notifications: `gae_notifq_push` copies and sanitises app/title/body (invalid UTF-8 → U+FFFD, control characters
  removed, cut on a UTF-8 boundary) and records the direction of each message.
- Date/time: `gae_fmt_time`, `gae_fmt_date` (Iraqi or MSA month names, English, 12/24 h, weekday, digit style).
- Strings: `gae_str` with a fallback language.

## Things the integrator decides
- Base direction per text: `GAE_DIR_AUTO` (first strong character, UAX #9), `GAE_DIR_AUTO_MAJORITY` (more Arabic than
  Latin letters → RTL; better for mixed notifications), or fixed.
- Whether a number with `%` should read `85%` in Arabic text: wrap it in LRI…PDI (U+2066 … U+2069); otherwise the Unicode
  algorithm gives `%85` (TEST_RESULTS.md).
- Digit style (keep, Arabic-Indic, Persian, Western).
- Firmware integration: GAE is a library. Getting it into the G2 firmware needs the vendor's build, signing and update
  process; this work does not modify, repackage or re-sign firmware and does not flash devices.
