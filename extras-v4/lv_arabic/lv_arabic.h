/* ============================================================================
 * lv_arabic - production Arabic text layer for LVGL 9.3 on embedded targets.
 *
 * Built on the Grandma Arabic Engine (GAE). GAE performs Arabic shaping (joining,
 * ligatures, lam-alef), BiDi reordering, kashida justification and pixel word-wrap,
 * producing a VISUAL-order UTF-8 string. LVGL then draws that string with its own
 * BiDi and Arabic shaping turned OFF, so the two never fight.
 *
 * Drop-in: link liblv_arabic.a and include this header. No dynamic allocation in
 * the hot path - the caller owns one lv_arabic_t per task (static / pool / stack).
 * Thread-safe: one handle per concurrent task.
 *
 * Copyright: clean-room implementation. License: see project LICENSE.
 * ==========================================================================*/
#ifndef LV_ARABIC_H
#define LV_ARABIC_H

#include <stdint.h>
#include <stddef.h>
#include "gae.h"
#include "gae_ctx.h"
#include "gae_font.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LV_ARABIC_VERSION_MAJOR 1
#define LV_ARABIC_VERSION_MINOR 0
#define LV_ARABIC_VERSION_PATCH 0
#define LV_ARABIC_VERSION_STR   "1.0.0"

/* One handle per task/thread. ~10 KB (holds the GAE work context). Place it in
 * static storage, a pool, or on a task stack - never share between threads. */
typedef struct {
    gae_ctx_t  ctx;    /* GAE scratch (no globals, no big call-path stack) */
    gae_opts_t opts;   /* base direction + digit mode */
} lv_arabic_t;

/* Initialise a handle: base dir AUTO, digits kept as-is. */
void lv_arabic_init(lv_arabic_t *a);

/* Dynamic configuration (language switching at runtime). */
void lv_arabic_set_base_dir(lv_arabic_t *a, gae_dir_t dir);
void lv_arabic_set_digits  (lv_arabic_t *a, gae_digit_mode_t mode);

/* Shape+reorder a logical UTF-8 string into a visual-order UTF-8 string ready for
 * an LVGL label. `out` is NUL-terminated on success. Returns 0 (GAE_OK) or a
 * negative gae_status_t. */
int lv_arabic_shape  (lv_arabic_t *a, const char *logical_utf8, char *out, size_t out_cap);
int lv_arabic_shape_n(lv_arabic_t *a, const char *logical_utf8, size_t in_len,
                      char *out, size_t out_cap, size_t *out_len);

/* Measure the rendered width (px) of a logical string using `font` (or the global
 * font chain when font is NULL). Shapes first so Arabic forms are measured. */
int lv_arabic_measure(lv_arabic_t *a, const char *logical_utf8,
                      const gae_font_t *font, int *width_px);

/* Pixel word-wrap: lay the logical text into lines no wider than max_px. Each line
 * is shaped to visual order and written NUL-terminated, back to back, into out[].
 * line_off[i] receives the byte offset of line i inside out[]. Returns the line
 * count, or a negative gae_status_t. */
int lv_arabic_wrap(lv_arabic_t *a, const char *logical_utf8, int max_px,
                   const gae_font_t *font, char *out, size_t out_cap,
                   uint16_t *line_off, int max_lines);

/* Kashida-justify a single logical line to exactly fit (<=) target_px by elongating
 * letter joins. Output is visual-order UTF-8, NUL-terminated. */
int lv_arabic_justify(lv_arabic_t *a, const char *logical_utf8, int target_px,
                      const gae_font_t *font, char *out, size_t out_cap);

const char *lv_arabic_version(void);

#if defined(GAE_WITH_LVGL) && GAE_WITH_LVGL
#include "lvgl.h"
/* Convenience: set an lv_label's text to the shaped/reordered form (base dir LTR,
 * because the text is already visual-order). */
void lv_arabic_label(lv_arabic_t *a, lv_obj_t *label, const char *logical_utf8);
#endif

#ifdef __cplusplus
}
#endif
#endif /* LV_ARABIC_H */
