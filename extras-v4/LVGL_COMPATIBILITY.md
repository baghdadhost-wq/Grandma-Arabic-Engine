# LVGL_COMPATIBILITY  (LVGL 9.3)

GAE is independent of LVGL. LVGL is **not** vendored here. This document plus
`lvgl/gae_lvgl.{h,c}` is a thin, optional adapter.

## Division of responsibility
- **GAE** does Unicode shaping (contextual forms), lam-alef ligatures, harakat
  handling and BiDi, producing a **visual-order UTF-8 string**.
- **LVGL** draws that string and renders glyphs from a font. LVGL's own
  shaping/bidi is **turned off** so the two never conflict.

## Required LVGL build settings
```
LV_USE_BIDI        0     /* GAE owns bidi/shaping */
LV_USE_ARABIC_PERSIAN_CHARS 0   /* GAE already emitted presentation forms */
LV_FONT_FMT_TXT_LARGE 1  /* if your Arabic font is large */
```

## Font requirement (important)
GAE outputs **Unicode Presentation Forms-B** (U+FE70–U+FEFF) and the lam-alef
ligatures (U+FEF5–U+FEFC). Your LVGL font **must contain glyphs for that range**
(plus any Latin/digits you use). GAE does not carry glyph bitmaps — it decides
*which* glyph; the font supplies the *picture*. Build the font with
`lv_font_conv` including ranges `0x20-0x7E, 0x660-0x66C, 0xFE70-0xFEFF`.

## Usage
```c
#include "gae_lvgl.h"
char vis[256]; size_t n;
gae_lvgl_prepare("لديك 15 رسالة", 0 /*strlen computed by caller*/, vis, sizeof vis, &n);
vis[n] = 0;
lv_label_set_text(label, vis);
lv_obj_set_style_base_dir(label, LV_BASE_DIR_LTR, 0); /* text is already visual */
```
Or, with `-DGAE_WITH_LVGL` and LVGL on the include path, call
`gae_lvgl_set_label(label, "لديك 15 رسالة")` directly.

## Width / alignment
Use `gae_text_measure()` (font manager) for pixel width if you need manual
right-alignment; otherwise let LVGL align the (LTR) visual string to the right.

## Documented differences vs. the reference stack
The reference device uses LVGL 9.3 with a custom Ambiq renderer. GAE sits one
layer above the renderer: it needs only the font-glyph range above and
`LV_USE_BIDI 0`. No renderer change is required. If the reference build cannot
disable `LV_USE_BIDI`, feed GAE output through a label with bidi forced LTR as
shown; results are identical.
