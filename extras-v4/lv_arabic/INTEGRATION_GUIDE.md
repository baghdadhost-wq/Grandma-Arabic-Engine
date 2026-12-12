# lv_arabic — Integration Guide (v1.0.0)

A production, drop-in Arabic text layer for **LVGL 9.3** on resource-constrained
embedded systems. Built on the Grandma Arabic Engine (GAE 4.0.0).

## What it does

- Arabic **shaping** (joining forms, lam-alef ligatures, harakat kept with their base)
- **BiDi** reordering (mixed Arabic / Latin / numbers / `%` / brackets)
- **Kashida** (tatweel) justification to a pixel width
- **Pixel-based word wrap** for small displays
- **Arabic-Indic digits** (٠١٢٣…) and dynamic **language switching**
- No `malloc` in the hot path; **one handle per task** → thread-safe

The engine outputs a **visual-order** UTF-8 string. LVGL draws it left-to-right with
its own BiDi/shaping **off**, so the two never reorder the same text twice.

## Files you need

```
include/        gae.h gae_ctx.h gae_font.h      (engine headers)
arabic/         gae_arabic_tables.h             (data)
lv_arabic/      lv_arabic.h lv_arabic.c         (this layer)
liblv_arabic.a                                  (one archive: engine + layer)
```

`liblv_arabic.a` is self-contained — link just this one archive.

## Build the archive

```sh
cd lv_arabic
./build_lv_arabic.sh          # -> out/desktop, out/arm-linux, out/arm-cortex-m
# or CMake:
cmake -S . -B build && cmake --build build      # -> build/liblv_arabic.a
```

For the `lv_*` label helper also pass `-DGAE_WITH_LVGL=ON` with LVGL on the include path.

## LVGL configuration (once)

```c
#define LV_USE_BIDI        0   /* GAE owns BiDi */
/* Register a font containing Arabic Presentation Forms-B (U+FE70..U+FEFF)
   and the lam-alef ligatures (U+FEF5..U+FEFC). */
```

## Minimal use

```c
#include "lv_arabic.h"

static lv_arabic_t ar;          /* ~10 KB; one per task, static/pool/stack */

void ui_init(void){
    lv_arabic_init(&ar);

    char visual[256];
    lv_arabic_shape(&ar, "مرحبا بالعالم", visual, sizeof visual);

    lv_obj_t *lbl = lv_label_create(lv_scr_act());
    lv_obj_set_style_base_dir(lbl, LV_BASE_DIR_LTR, 0);   /* already visual-order */
    lv_label_set_text(lbl, visual);
}
```

With `GAE_WITH_LVGL` you can skip the buffer:

```c
lv_arabic_label(&ar, lbl, "مرحبا بالعالم");
```

## API summary

| Function | Purpose |
|---|---|
| `lv_arabic_init(a)` | init handle (base dir AUTO, digits kept) |
| `lv_arabic_set_base_dir(a,dir)` | force RTL/LTR/AUTO |
| `lv_arabic_set_digits(a,mode)` | KEEP / ARABIC_INDIC / EXT / WESTERN |
| `lv_arabic_shape(a,in,out,cap)` | logical UTF-8 → visual UTF-8 |
| `lv_arabic_shape_n(a,in,len,out,cap,&out_len)` | same, explicit length |
| `lv_arabic_measure(a,in,font,&px)` | rendered width in px |
| `lv_arabic_wrap(a,in,max_px,font,out,cap,off,maxlines)` | wrap to lines |
| `lv_arabic_justify(a,in,target_px,font,out,cap)` | kashida-justify one line |
| `lv_arabic_label(a,lbl,in)` | set an `lv_label` (needs `GAE_WITH_LVGL`) |

All return `0` (`GAE_OK`) or a negative `gae_status_t`.

## Fonts & measurement

`lv_arabic_measure`, `_wrap` and `_justify` need per-glyph advances. Describe your
font once with a `gae_font_t` (default advance + optional per-glyph metrics + coverage
ranges) and pass it, or register a fallback chain with `gae_font_chain_add()` and pass
`NULL`. Transparent marks (harakat) measure as 0 width automatically.

## Threading

One `lv_arabic_t` per concurrent task. The handle holds all scratch, so no globals
are touched on the shaping path (verified race-free; see `tests/`). Never share a
single handle across threads.

## Memory

| Item | Cost |
|---|---|
| `lv_arabic_t` (GAE_MAX_CPS=512) | ~10 KB RAM, caller-owned |
| Call-path stack | a few hundred bytes |
| Code (Cortex-M4, `-Os`) | ~10–12 KB flash |

Lower `GAE_MAX_CPS` at build time (e.g. `-DGAE_MAX_CPS=128`) to shrink the handle.

## Tests

```sh
cmake -S . -B build && cmake --build build && ./build/test_lv_arabic
# ARM: arm-linux-gnueabihf-gcc -static ... out/arm-linux/liblv_arabic.a && qemu-arm-static ...
```
