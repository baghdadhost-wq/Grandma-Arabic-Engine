/* Grandma Arabic Engine v4 - bitmap font lookup and fallback chains. */
#include "gae_bfont.h"

const gae_glyph_t *gae_bfont_find(const gae_bfont_t *f, uint32_t cp){
    size_t lo = 0, hi;
    if (!f || !f->nglyphs) return NULL;
    hi = f->nglyphs;
    while (lo < hi) {
        size_t mid = (lo + hi) >> 1;
        uint32_t c = f->glyphs[mid].cp;
        if (c == cp) return &f->glyphs[mid];
        if (c < cp) lo = mid + 1; else hi = mid;
    }
    return NULL;
}

int gae_fontset_init(gae_fontset_t *fs, const gae_bfont_t *const *fonts, unsigned n){
    unsigned i;
    if (!fs || !fonts || !n || n > GAE_FONTSET_MAX) return -3;
    fs->n = 0; fs->ascent = 0; fs->descent = 0; fs->mark_h = 0; fs->line_gap = 0;
    for (i = 0; i < n; i++) {
        const gae_bfont_t *f = fonts[i];
        if (!f || (f->bpp != 4 && f->bpp != 1)) return -6;
        fs->f[fs->n++] = f;
        if (f->ascent > fs->ascent) fs->ascent = f->ascent;
        if (f->descent > fs->descent) fs->descent = f->descent;
        if (f->mark_h > fs->mark_h) fs->mark_h = f->mark_h;
    }
    fs->line_gap = (uint8_t)(fonts[0]->px / 8u + 1u);
    return 0;
}

const gae_glyph_t *gae_fontset_glyph(const gae_fontset_t *fs, uint32_t cp, const gae_bfont_t **font){
    for (unsigned i = 0; i < fs->n; i++) {
        const gae_glyph_t *g = gae_bfont_find(fs->f[i], cp);
        if (g) { if (font) *font = fs->f[i]; return g; }
    }
    if (font) *font = NULL;
    return NULL;
}

unsigned gae_fontset_advance(const gae_fontset_t *fs, uint32_t cp){
    const gae_glyph_t *g = gae_fontset_glyph(fs, cp, NULL);
    if (g) return g->adv;
    return (unsigned)fs->f[0]->px / 2u + 2u;   /* missing-glyph box */
}
