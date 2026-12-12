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
#endif
