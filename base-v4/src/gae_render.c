/* Grandma Arabic Engine v4 - software renderer. */
#include "gae_render.h"
#include <string.h>

size_t gae_surface_bytes(gae_pxfmt_t fmt, uint16_t w, uint16_t h){
    size_t stride = fmt == GAE_PX_L8 ? w : fmt == GAE_PX_L4 ? (w + 1u) / 2u : (w + 7u) / 8u;
    return stride * h;
}

int gae_surface_init(gae_surface_t *s, void *buf, size_t bytes, gae_pxfmt_t fmt, uint16_t w, uint16_t h){
    if (!s || !buf || !w || !h || fmt > GAE_PX_L1) return -3;
    if (bytes < gae_surface_bytes(fmt, w, h)) return -1;
    s->buf = (uint8_t *)buf; s->w = w; s->h = h; s->fmt = (uint8_t)fmt;
    s->stride = (uint16_t)(fmt == GAE_PX_L8 ? w : fmt == GAE_PX_L4 ? (w + 1u) / 2u : (w + 7u) / 8u);
    s->cx0 = 0; s->cy0 = 0; s->cx1 = (int16_t)w; s->cy1 = (int16_t)h; s->clipped = 0;
    return 0;
}

void gae_surface_clip(gae_surface_t *s, int x0, int y0, int x1, int y1){
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > s->w) x1 = s->w;
    if (y1 > s->h) y1 = s->h;
    s->cx0 = (int16_t)x0; s->cy0 = (int16_t)y0; s->cx1 = (int16_t)x1; s->cy1 = (int16_t)y1;
}

static void put(gae_surface_t *s, int x, int y, unsigned v){
    uint8_t *p;
    switch (s->fmt) {
    case GAE_PX_L8: s->buf[(size_t)y * s->stride + (size_t)x] = (uint8_t)(v * 17u); break;
    case GAE_PX_L4:
        p = &s->buf[(size_t)y * s->stride + (size_t)(x >> 1)];
        *p = (x & 1) ? (uint8_t)((*p & 0xF0u) | v) : (uint8_t)((*p & 0x0Fu) | (v << 4));
        break;
    default:
        p = &s->buf[(size_t)y * s->stride + (size_t)(x >> 3)];
        if (v >= 8u) *p |= (uint8_t)(0x80u >> (x & 7)); else *p &= (uint8_t)~(0x80u >> (x & 7));
        break;
    }
}

uint8_t gae_surface_get(const gae_surface_t *s, int x, int y){
    uint8_t b;
    if (x < 0 || y < 0 || x >= s->w || y >= s->h) return 0;
    switch (s->fmt) {
    case GAE_PX_L8: return (uint8_t)((s->buf[(size_t)y * s->stride + (size_t)x] + 8u) / 17u);
    case GAE_PX_L4: b = s->buf[(size_t)y * s->stride + (size_t)(x >> 1)]; return (x & 1) ? (b & 15u) : (b >> 4);
    default: b = s->buf[(size_t)y * s->stride + (size_t)(x >> 3)]; return (b & (0x80u >> (x & 7))) ? 15u : 0u;
    }
}

void gae_surface_fill(gae_surface_t *s, int x, int y, int w, int h, uint8_t v){
    int x1 = x + w, y1 = y + h;
    if (x < s->cx0) x = s->cx0;
    if (y < s->cy0) y = s->cy0;
    if (x1 > s->cx1) x1 = s->cx1;
    if (y1 > s->cy1) y1 = s->cy1;
    for (int yy = y; yy < y1; yy++) for (int xx = x; xx < x1; xx++) put(s, xx, yy, v & 15u);
}

void gae_surface_clear(gae_surface_t *s, uint8_t v){
    uint8_t b;
    if (!s || !s->buf) return;
    v &= 15u;
    b = s->fmt == GAE_PX_L8 ? (uint8_t)(v * 17u) : s->fmt == GAE_PX_L4 ? (uint8_t)(v | (v << 4)) : (uint8_t)(v >= 8u ? 0xFFu : 0u);
    memset(s->buf, b, (size_t)s->stride * s->h);    /* whole buffer, independent of the clip */
}

void gae_surface_rect(gae_surface_t *s, int x, int y, int w, int h, uint8_t v){
    if (w <= 0 || h <= 0) return;
    gae_surface_fill(s, x, y, w, 1, v);
    gae_surface_fill(s, x, y + h - 1, w, 1, v);
    gae_surface_fill(s, x, y, 1, h, v);
    gae_surface_fill(s, x + w - 1, y, 1, h, v);
}

static inline unsigned blend(unsigned d, unsigned ink, unsigned a){
    /* src-over: v = d + (ink - d) * a / 15, rounded (same formula in every path) */
    int v;
    if (a == 15u) return ink;
    v = (int)d + (((int)ink - (int)d) * (int)a + (ink >= d ? 7 : -7)) / 15;
    return v > 15 ? 15u : (unsigned)v;
}

static void draw_glyph_slow(gae_surface_t *s, const gae_bfont_t *f, const gae_glyph_t *g, int x, int y, unsigned ink){
    for (unsigned gy = 0; gy < g->h; gy++) {
        int py = y + (int)gy;
        for (unsigned gx = 0; gx < g->w; gx++) {
            int px = x + (int)gx;
            unsigned a = gae_glyph_px(f, g, gx, gy);
            if (!a) continue;
            if (px < s->cx0 || py < s->cy0 || px >= s->cx1 || py >= s->cy1) { s->clipped++; continue; }
            put(s, px, py, blend(gae_surface_get(s, px, py), ink, a));
        }
    }
}

void gae_draw_glyph(gae_surface_t *s, const gae_bfont_t *f, const gae_glyph_t *g, int x, int y, uint8_t ink){
    unsigned gy, gx, stride;
    if (!s || !f || !g || !g->w || !g->h) return;
    ink &= 15u;
    if (f->bpp != 4 || x < s->cx0 || y < s->cy0 || x + (int)g->w > s->cx1 || y + (int)g->h > s->cy1) {
        draw_glyph_slow(s, f, g, x, y, ink);        /* 1 bpp fonts and glyphs touching the clip edge */
        return;
    }
    stride = (g->w + 1u) >> 1;
    for (gy = 0; gy < g->h; gy++) {                 /* fast path: 4 bpp glyph fully inside the clip */
        const uint8_t *src = f->bitmap + g->off + gy * stride;
        uint8_t *row = s->buf + (size_t)(y + (int)gy) * s->stride;
        for (gx = 0; gx < g->w; gx++) {
            unsigned a = (gx & 1u) ? (src[gx >> 1] & 15u) : (src[gx >> 1] >> 4);
            unsigned px = (unsigned)x + gx;
            if (!a) continue;
            switch (s->fmt) {
            case GAE_PX_L8: { uint8_t *p = row + px; *p = (uint8_t)(blend((*p + 8u) / 17u, ink, a) * 17u); break; }
            case GAE_PX_L4: { uint8_t *p = row + (px >> 1);
                if (px & 1u) *p = (uint8_t)((*p & 0xF0u) | blend(*p & 15u, ink, a));
                else         *p = (uint8_t)((*p & 0x0Fu) | (blend(*p >> 4, ink, a) << 4));
                break; }
            default: { uint8_t *p = row + (px >> 3), m = (uint8_t)(0x80u >> (px & 7u));
                unsigned v = blend((*p & m) ? 15u : 0u, ink, a);
                if (v >= 8u) *p |= m; else *p &= (uint8_t)~m;
                break; }
            }
        }
    }
}
