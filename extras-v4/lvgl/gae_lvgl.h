#ifndef GAE_LVGL_H
#define GAE_LVGL_H
#include "gae.h"
#include "gae_ctx.h"
/* Independent LVGL 9.3 compatibility layer.
 *
 * GAE does its own Arabic shaping + BiDi, producing a VISUAL-order UTF-8 string.
 * LVGL then draws that string left-to-right with Arabic shaping/bidi turned OFF,
 * so GAE and LVGL never fight over reordering. This header has NO dependency on
 * LVGL itself; the thin bindings that touch lv_* are compiled only when the
 * application defines GAE_WITH_LVGL and provides LVGL 9.3 on the include path.
 *
 * Integration (documented in LVGL_COMPATIBILITY.md):
 *   1. Build LVGL 9.3 with LV_USE_BIDI 0 (GAE owns bidi).
 *   2. Register an Arabic font with the Presentation Forms-B glyphs (U+FE70..U+FEFF)
 *      and the lam-alef ligatures (U+FEF5..U+FEFC).
 *   3. Call gae_lvgl_prepare() on your logical text, feed the result to the label.
 */
int gae_lvgl_prepare(const char *logical_utf8, size_t in_len,
                     char *visual_utf8, size_t cap, size_t *out_len);
/* v4.0: stack-light, thread-safe variant. Caller owns one gae_ctx_t per task. */
int gae_lvgl_prepare_ctx(gae_ctx_t *ctx, const char *logical_utf8, size_t in_len,
                     char *visual_utf8, size_t cap, size_t *out_len);
#ifdef GAE_WITH_LVGL
#include "lvgl.h"
/* Set an lv_label to shaped/bidi visual text (base dir auto). */
void gae_lvgl_set_label(lv_obj_t *label, const char *logical_utf8);
#endif
#endif
