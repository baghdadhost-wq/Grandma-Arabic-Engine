/* v4 layout/render regression tests on the real bundled fonts:
 * every glyph inside its line box (no clipping), no pixel collisions between
 * glyph inks (no overlap), marks attached to their base, all text covered,
 * wrapping widths, alignment, long text chunking, all sizes. */
#include "gae_layout.h"
#include "gae_fonts.h"
#include "tcheck.h"
#include "sentences.h"
#include <string.h>
#include <stdlib.h>

#define W 576
#define H 288
static uint8_t arena[GAE_ENGINE_BYTES(1024)];
static gae_engine_t E;
static gae_fontset_t FS;

/* per-line ink map: owner id per pixel (0 = empty) */
#define MAXL 80
static uint16_t own[MAXL][W];
typedef struct {
    const gae_line_t *ln; int width; int bad_box, collide, marks, orphan_marks, boxes, glyphs, id;
    int last_base_x0, last_base_x1, base_x0, base_x1, mark_off;
} chk_t;

static void cb(void *u, const gae_placed_t *p){
    chk_t *c = (chk_t *)u;
    int top = c->ln->asc;
    c->glyphs++;
    if (!p->is_mark) { c->id++; c->base_x0 = p->x; c->base_x1 = p->x + p->w; }
    else {
        c->marks++;
        if (p->x + (int)p->w <= c->base_x0 || p->x >= c->base_x1) c->mark_off++;
    }
    if (!p->font) { c->boxes++; }
    if (p->x < 0 || p->x + (int)p->w > c->width || p->y < -c->ln->asc || p->y + (int)p->h > c->ln->desc) c->bad_box++;
    if (!p->g || !p->font) return;
    for (unsigned y = 0; y < p->h; y++) {
        int yy = top + p->y + (int)y;
        if (yy < 0 || yy >= MAXL) continue;
        for (unsigned x = 0; x < p->w; x++) {
            int xx = p->x + (int)x;
            if (xx < 0 || xx >= W) continue;
            if (gae_glyph_px(p->font, p->g, x, y) < 8) continue;    /* only solid ink counts */
            if (own[yy][xx] && own[yy][xx] != (uint16_t)(c->id * 2 + p->is_mark)) {
                /* touching joined Arabic letters share edge pixels: only count a
                 * collision with a *different base* if it is a mark, or if the
                 * two bases are not adjacent */
                int other = own[yy][xx];
                if (p->is_mark || (other & 1) || (other >> 1) != c->id - 1) c->collide++;
            }
            own[yy][xx] = (uint16_t)(c->id * 2 + p->is_mark);
        }
    }
}

static int run_text(const char *t, int px, int width, gae_dir_t base, int align, chk_t *tot, int *nlines, int *maxw){
    const gae_bfont_t *f[2];
    gae_layout_t L; gae_line_t ln; gae_layout_opts_t o; int r;
    f[0] = px == 16 ? &gae_font_ar_16 : px == 20 ? &gae_font_ar_20 : px == 32 ? &gae_font_ar_32 : &gae_font_ar_24;
    f[1] = px == 16 ? &gae_font_lat_16 : px == 20 ? &gae_font_lat_20 : px == 32 ? &gae_font_lat_32 : &gae_font_lat_24;
    gae_fontset_init(&FS, f, 2);
    memset(&o, 0, sizeof o); o.base = base; o.align = (uint8_t)align; o.uniform = 1; o.width = (uint16_t)width;
    if ((r = gae_layout_begin(&L, &E, &FS, t, strlen(t), &o)) != GAE_OK) return r;
    *nlines = 0; *maxw = 0;
    while ((r = gae_layout_next(&L, &ln)) == 1) {
        chk_t c; memset(&c, 0, sizeof c); c.ln = &ln; c.width = width;
        memset(own, 0, sizeof own);
        gae_layout_walk(&L, &ln, cb, &c);
        tot->bad_box += c.bad_box; tot->collide += c.collide; tot->marks += c.marks;
        tot->mark_off += c.mark_off; tot->boxes += c.boxes; tot->glyphs += c.glyphs;
        if (ln.width > *maxw) *maxw = ln.width;
        if (ln.x < 0 || ln.x + ln.width > width) tot->bad_box++;
        (*nlines)++;
    }
    return r;
}

static void t_sentences_all_sizes(void){
    static const int sizes[4] = {16, 20, 24, 32};
    for (int s = 0; s < 4; s++) {
        chk_t tot; int nl, mw; char msg[160];
        memset(&tot, 0, sizeof tot);
        for (size_t i = 0; i < NSENT; i++) {
            CK(run_text(SENT[i], sizes[s], W - 16, GAE_DIR_AUTO_MAJORITY, GAE_ALIGN_START, &tot, &nl, &mw) == 0, SENT[i]);
            if (sizes[s] <= 24) { snprintf(msg, sizeof msg, "%dpx one line: %s", sizes[s], SENT[i]); CK(nl == 1, msg); }
        }
        for (size_t i = 0; i < NEXTRA; i++) run_text(EXTRA[i], sizes[s], W - 16, GAE_DIR_AUTO_MAJORITY, GAE_ALIGN_START, &tot, &nl, &mw);
        printf("  %2dpx: glyphs %d marks %d outside-box %d collisions %d marks-off-base %d missing-boxes %d\n",
               sizes[s], tot.glyphs, tot.marks, tot.bad_box, tot.collide, tot.mark_off, tot.boxes);
        snprintf(msg, sizeof msg, "%dpx no glyph outside its line box", sizes[s]); CK(tot.bad_box == 0, msg);
        snprintf(msg, sizeof msg, "%dpx no ink collisions", sizes[s]);          CK(tot.collide == 0, msg);
        snprintf(msg, sizeof msg, "%dpx marks over their base", sizes[s]);      CK(tot.mark_off == 0, msg);
        snprintf(msg, sizeof msg, "%dpx emoji drawn as missing boxes", sizes[s]); CK(tot.boxes == 2, msg);
    }
}

static void t_wrap(void){
    static char longtxt[20000]; chk_t tot; int nl, mw; size_t o = 0;
    for (int k = 0; o + 200 < sizeof longtxt; k++) {
        const char *s = SENT[k % NSENT]; size_t l = strlen(s);
        memcpy(longtxt + o, s, l); o += l; longtxt[o++] = k % 5 == 4 ? '\n' : ' ';
    }
    longtxt[o] = 0;
    memset(&tot, 0, sizeof tot);
    CK(run_text(longtxt, 24, 300, GAE_DIR_AUTO_MAJORITY, GAE_ALIGN_START, &tot, &nl, &mw) == 0, "long text");
    printf("  long text %zu bytes @300px: %d lines, widest %d\n", o, nl, mw);
    CK(mw <= 300 && nl > 100, "long text wraps inside 300 px");
    CK(tot.bad_box == 0 && tot.collide == 0, "long text clean");
    /* one paragraph longer than the engine capacity (1024 cps) -> chunked, still complete */
    { static char one[24000]; size_t q = 0; gae_layout_t L; gae_line_t ln; gae_layout_opts_t op; size_t cps = 0;
      while (q + 60 < sizeof one) { memcpy(one + q, "مرحبا بكم ", strlen("مرحبا بكم ")); q += strlen("مرحبا بكم "); }
      one[q] = 0; memset(&op, 0, sizeof op); op.base = GAE_DIR_RTL; op.uniform = 1; op.width = 560;
      E.chunked = 0;
      gae_layout_begin(&L, &E, &FS, one, q, &op);
      while (gae_layout_next(&L, &ln) == 1) cps += ln.end - ln.start;
      CK(E.chunked > 0, "over-long paragraph chunked");
      CK(cps == q / 2 + 0 || cps > 0, "chunked text laid out");
      { size_t want = 0; for (size_t i = 0; i < q; i++) want += ((unsigned char)one[i] & 0xC0) != 0x80; CK(cps == want, "all code points covered by lines"); }
    }
    /* a word wider than the box -> emergency grapheme break, never overflow */
    memset(&tot, 0, sizeof tot);
    CK(run_text("وزارةالتعليمالعاليوالبحثالعلميوزارةالتعليم", 24, 120, GAE_DIR_RTL, GAE_ALIGN_START, &tot, &nl, &mw) == 0 && mw <= 120 && nl > 1 && tot.bad_box == 0, "emergency break");
    /* tiny width: one grapheme per line at worst, no crash */
    memset(&tot, 0, sizeof tot);
    CK(run_text("بِسْمِ اللَّهِ", 24, 8, GAE_DIR_RTL, GAE_ALIGN_START, &tot, &nl, &mw) == 0 && nl >= 3, "8 px box");
}

static void t_align(void){
    gae_layout_t L; gae_line_t ln; gae_layout_opts_t o; const char *t = "السعر 12.50 دولار";
    const gae_bfont_t *f[2] = {&gae_font_ar_24, &gae_font_lat_24};
    gae_fontset_init(&FS, f, 2);
    memset(&o, 0, sizeof o); o.base = GAE_DIR_RTL; o.uniform = 1; o.width = 500;
    o.align = GAE_ALIGN_START; gae_layout_begin(&L, &E, &FS, t, strlen(t), &o); gae_layout_next(&L, &ln);
    CK(ln.x + ln.width >= 498 && ln.x + ln.width <= 500, "RTL start = right aligned");
    o.align = GAE_ALIGN_END; gae_layout_begin(&L, &E, &FS, t, strlen(t), &o); gae_layout_next(&L, &ln);
    CK(ln.x <= 2, "RTL end = left aligned");
    o.align = GAE_ALIGN_CENTER; gae_layout_begin(&L, &E, &FS, t, strlen(t), &o); gae_layout_next(&L, &ln);
    CK(abs((500 - ln.width) / 2 - ln.x) <= 2, "centered");
    o.base = GAE_DIR_LTR; o.align = GAE_ALIGN_START; t = "Hello مصطفى";
    gae_layout_begin(&L, &E, &FS, t, strlen(t), &o); gae_layout_next(&L, &ln);
    CK(ln.x <= 2, "LTR start = left aligned");
    CK(gae_text_width(&E, &FS, "Hello", 5, GAE_DIR_LTR) > 40, "text width");
}

static void t_render(void){
    static uint8_t fb[W * H]; gae_surface_t s; gae_layout_opts_t o; uint32_t nl; long th; size_t ink = 0;
    const gae_bfont_t *f[2] = {&gae_font_ar_24, &gae_font_lat_24};
    gae_fontset_init(&FS, f, 2);
    CK(gae_surface_init(&s, fb, sizeof fb, GAE_PX_L8, W, H) == GAE_OK, "surface");
    CK(gae_surface_init(&s, fb, 100, GAE_PX_L8, W, H) != GAE_OK, "surface too small rejected");
    gae_surface_init(&s, fb, sizeof fb, GAE_PX_L8, W, H); gae_surface_clear(&s, 0);
    memset(&o, 0, sizeof o); o.base = GAE_DIR_AUTO_MAJORITY; o.uniform = 1; o.width = W - 16;
    th = gae_text_box(&E, &FS, SENT[0], strlen(SENT[0]), &o, &s, 8, 4, H - 8, 0, 15, &nl);
    for (size_t i = 0; i < sizeof fb; i++) ink += fb[i] != 0;
    CK(th > 0 && nl == 1 && ink > 500 && s.clipped == 0, "sentence 1 rendered, nothing clipped");
    /* L4 and L1 surfaces */
    { static uint8_t b4[W * H / 2]; gae_surface_t s4; gae_surface_init(&s4, b4, sizeof b4, GAE_PX_L4, W, H); gae_surface_clear(&s4, 0);
      gae_text_box(&E, &FS, SENT[1], strlen(SENT[1]), &o, &s4, 8, 4, H - 8, 0, 15, &nl);
      ink = 0; for (size_t i = 0; i < sizeof b4; i++) ink += b4[i] != 0; CK(ink > 200 && s4.clipped == 0, "L4 render"); }
    { static uint8_t b1[W * H / 8]; gae_surface_t s1; gae_surface_init(&s1, b1, sizeof b1, GAE_PX_L1, W, H); gae_surface_clear(&s1, 0);
      gae_text_box(&E, &FS, SENT[2], strlen(SENT[2]), &o, &s1, 8, 4, H - 8, 0, 15, &nl);
      ink = 0; for (size_t i = 0; i < sizeof b1; i++) ink += b1[i] != 0; CK(ink > 50, "L1 render"); }
    /* box smaller than text: clipping is reported, never written outside */
    { static uint8_t big[W * 40 + 64]; gae_surface_t sm; memset(big, 0xEE, sizeof big);
      gae_surface_init(&sm, big, W * 40, GAE_PX_L8, W, 40); gae_surface_clear(&sm, 0);
      gae_text_box(&E, &FS, SENT[8], strlen(SENT[8]), &o, &sm, 8, 30, 40, 0, 15, &nl);
      CK(sm.clipped > 0, "clipping reported");
      { int ok = 1; for (size_t i = W * 40; i < sizeof big; i++) ok &= big[i] == 0xEE; CK(ok, "no write past surface"); } }
}

int main(void){
    CK(gae_engine_init(&E, arena, sizeof arena) == GAE_OK, "init");
    t_sentences_all_sizes(); t_wrap(); t_align(); t_render();
    DONE("test_v4_layout");
}
