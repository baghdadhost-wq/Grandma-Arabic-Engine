/* Grandma Arabic Engine v4 - dynamic text layout (runtime, pixel based).
 *
 * Text is processed paragraph by paragraph straight from the caller's UTF-8
 * buffer, so arbitrarily long texts (lectures, teleprompter scripts) need only
 * the engine arena for ONE paragraph. A paragraph longer than the arena is
 * processed in chunks cut at a space (counted in e->chunked, see
 * KNOWN_LIMITATIONS.md).  Lines are fitted with real glyph advances, then
 * reordered per line (UAX #9 L1/L2) and drawn with marks placed on their base.
 */
#ifndef GAE_LAYOUT_H
#define GAE_LAYOUT_H
#include "gae_engine.h"
#include "gae_bfont.h"
#include "gae_render.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum { GAE_ALIGN_START = 0, GAE_ALIGN_END, GAE_ALIGN_CENTER, GAE_ALIGN_LEFT, GAE_ALIGN_RIGHT } gae_align_t;

typedef struct {
    gae_dir_t base;          /* paragraph direction: LTR, RTL or AUTO (first strong)  */
    uint8_t   align;         /* gae_align_t                                         */
    uint8_t   digits;        /* GAE_DIGITS_*                                        */
    uint8_t   shape_flags;   /* GAE_SHAPE_*                                         */
    uint8_t   uniform;       /* 1: every line at least the font-set height (default) */
    uint16_t  width;         /* line box width in pixels                            */
} gae_layout_opts_t;

typedef struct {
    size_t   para_off;       /* byte offset of the paragraph/chunk in the text       */
    uint16_t start, end;     /* code point range [start,end) inside that paragraph   */
    uint16_t width;          /* ink advance width (trailing spaces excluded)          */
    int16_t  x;              /* left offset inside the line box (alignment)           */
    uint8_t  asc, desc;      /* pixels above / below the baseline actually needed     */
    uint8_t  height;         /* asc + desc + line gap                                 */
    uint8_t  level;          /* paragraph embedding level (0 LTR, 1 RTL)              */
    uint8_t  flags;          /* GAE_LINE_*                                            */
} gae_line_t;
#define GAE_LINE_PARA_END   0x01u  /* last line of its paragraph       */
#define GAE_LINE_EMERGENCY  0x02u  /* had to break inside a word        */
#define GAE_LINE_CHUNKED    0x04u  /* paragraph was split (too long)    */

typedef struct {
    gae_engine_t        *e;
    const gae_fontset_t *fs;
    const char          *text;
    size_t               len;
    size_t               next_off;     /* byte offset of the next paragraph to load  */
    size_t               para_off;     /* byte offset of the loaded paragraph        */
    size_t               line_start;   /* next line starts at this code point        */
    gae_layout_opts_t    o;
    int8_t               cont_level;   /* level to reuse for a chunk continuation    */
    uint8_t              loaded;
    uint8_t              para_chunked;
    uint32_t             lines;        /* lines produced so far                      */
} gae_layout_t;

/* Placed glyph handed to gae_layout_walk callbacks (coordinates relative to
 * the line box: x from its left edge, y = top of the bitmap box measured from
 * the baseline, downwards positive). */
typedef struct {
    uint32_t           cp;       /* code point drawn (after shaping/mirroring)    */
    const gae_bfont_t *font;     /* NULL for a missing-glyph box                   */
    const gae_glyph_t *g;
    int16_t            x, y;
    uint16_t           w, h;
    uint16_t           logical;  /* index inside the paragraph                     */
    uint8_t            is_mark;
} gae_placed_t;
typedef void (*gae_placed_cb)(void *user, const gae_placed_t *pg);

int gae_layout_begin(gae_layout_t *L, gae_engine_t *e, const gae_fontset_t *fs,
                     const char *utf8, size_t len, const gae_layout_opts_t *opts);
/* Produce the next line: returns 1 (line written), 0 (end of text) or <0 error.
 * The line can be walked/rendered until the next call. */
int gae_layout_next(gae_layout_t *L, gae_line_t *line);
/* Visit the line's glyphs in visual order (marks after their base). */
int gae_layout_walk(gae_layout_t *L, const gae_line_t *line, gae_placed_cb cb, void *user);
/* Draw the line with its box top-left at (x,y). */
int gae_layout_draw(gae_layout_t *L, const gae_line_t *line, gae_surface_t *s, int x, int y, uint8_t ink);
/* Convenience: lay out and draw a whole text into a box, starting at pixel
 * row `scroll` of the laid-out text. Returns total text height in pixels
 * (so callers can size scrollbars) or <0. */
long gae_text_box(gae_engine_t *e, const gae_fontset_t *fs, const char *utf8, size_t len,
                  const gae_layout_opts_t *o, gae_surface_t *s, int x, int y, int h,
                  long scroll, uint8_t ink, uint32_t *nlines);
/* Width in pixels of a single-line string (no wrapping). */
long gae_text_width(gae_engine_t *e, const gae_fontset_t *fs, const char *utf8, size_t len, gae_dir_t base);

#ifdef __cplusplus
}
#endif
#endif
