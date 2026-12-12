#ifndef GAE_FONT_H
#define GAE_FONT_H
#include "gae.h"
typedef struct { uint32_t cp; uint8_t advance; } gae_glyph_metric_t;
typedef struct {
    const char *name;
    uint8_t default_advance;                 /* px advance when no per-glyph metric */
    const uint16_t (*ranges)[2]; int nranges;/* coverage ranges (inclusive) */
    const gae_glyph_metric_t *metrics; int nmetrics;
} gae_font_t;
int  gae_font_covers(const gae_font_t *f, uint32_t cp);
int  gae_font_advance(const gae_font_t *f, uint32_t cp);  /* px, 0 for transparent */
/* fallback chain: primary first, then fallbacks, for mixed Arabic/Latin. */
#define GAE_MAX_FONTS 4
void gae_font_chain_reset(void);
int  gae_font_chain_add(const gae_font_t *f);
const gae_font_t *gae_font_for(uint32_t cp);  /* first in chain covering cp, or primary */
/* measure visual-order string width in px using the chain. */
int  gae_text_measure(const uint32_t *visual, size_t n, int *width_px);

/* ===================== v4.0 additions ===================== */
/* Reentrant measure against an explicit font (no global chain state). If font is
 * NULL the global chain (gae_font_for) is used. */
int  gae_text_measure_font(const gae_font_t *font, const uint32_t *visual, size_t n, int *width_px);

/* Pixel-based word wrap of LOGICAL text: fill line_starts[] with start indices so
 * each line's rendered width stays <= max_px. Breaks at spaces; a word wider than
 * the line is hard-broken. Uses per-code-point advances from `font` (or the global
 * chain when font is NULL). Returns line count, or a negative gae_status_t. */
int  gae_wrap_px(const uint32_t *logical, size_t n, int max_px, const gae_font_t *font,
                 size_t *line_starts, size_t cap);

/* Kashida (tatweel, U+0640) justification of a VISUAL-order shaped line toward
 * target_px by elongating eligible letter joins. Never overshoots target. If the
 * line already reaches target, or no joins are eligible, it is copied unchanged.
 * `font` (or the global chain when NULL) supplies advances. */
int  gae_kashida_justify(const uint32_t *visual, size_t n, int target_px,
                         const gae_font_t *font, uint32_t *out, size_t cap, size_t *out_len);
#endif
