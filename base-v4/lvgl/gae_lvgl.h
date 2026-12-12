#ifndef GAE_LVGL_H
#define GAE_LVGL_H
#include "gae.h"
#include "gae_layout.h"
/* Independent LVGL 9.3 integration for Grandma Arabic Engine.
 *
 * Two levels, both with LVGL's own bidi/Arabic processing OFF (LV_USE_BIDI 0,
 * LV_USE_ARABIC_PERSIAN_CHARS 0), so GAE and LVGL never fight over reordering:
 *
 *  1. v3-compatible: gae_lvgl_prepare() turns logical text into a visual-order
 *     UTF-8 string for a stock lv_label + any lv_font_t (single line, marks
 *     drawn with the font's own offsets).
 *  2. v4 (recommended): gae_lv_font_t wraps a gae_fontset_t as an lv_font_t, and
 *     gae_lv_text_create() makes an LVGL object that lays out text with the
 *     GAE engine (pixel wrapping, per-line UAX #9, mark placement, scrolling)
 *     and draws every glyph through LVGL's own lv_draw_letter() pipeline.
 * This header has no LVGL dependency unless GAE_WITH_LVGL is defined.
 */
int gae_lvgl_prepare(const char *logical_utf8, size_t in_len,
                     char *visual_utf8, size_t cap, size_t *out_len);
#ifdef GAE_WITH_LVGL
#include "lvgl.h"
/* Set an lv_label to shaped/bidi visual text (base dir auto). */
void gae_lvgl_set_label(lv_obj_t *label, const char *logical_utf8);

typedef struct {
    lv_font_t            font;      /* must stay first: LVGL sees an lv_font_t */
    const gae_fontset_t *fs;
} gae_lv_font_t;
void gae_lv_font_init(gae_lv_font_t *f, const gae_fontset_t *fs);

typedef struct {
    gae_engine_t        *engine;    /* shared by all texts of one LVGL thread */
    gae_lv_font_t       *font;
    const char          *text;      /* UTF-8, must outlive the object        */
    size_t               len;
    gae_layout_opts_t    opts;      /* width is taken from the object        */
    int32_t              scroll;    /* pixel offset of the first visible row */
    int32_t              text_h;    /* filled after drawing: total height    */
    uint32_t             lines;     /* filled after drawing                  */
    int32_t              highlight_line;  /* -1 none; else row drawn inverted */
} gae_lv_text_t;
lv_obj_t *gae_lv_text_create(lv_obj_t *parent, gae_lv_text_t *state);
void gae_lv_text_set(lv_obj_t *obj, const char *utf8);
void gae_lv_text_scroll_to(lv_obj_t *obj, int32_t y);
#endif
#endif
