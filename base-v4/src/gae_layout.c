/* Grandma Arabic Engine v4 - dynamic pixel layout, per-line bidi, mark placement. */
#include "gae_layout.h"
#include "gae_unicode.h"
/* after gae_bidi_paragraph() e->ocls holds each code point's Bidi_Class:
 * use it instead of a fresh table lookup (marks = NSM, zero width = NSM/BN/B/explicit) */
#define E_MARK(e, i) ((e)->ocls[i] == GAE_BC_NSM)
#define E_ZW(e, i)   (gae_cls_zero_width((e)->ocls[i]))

static int is_para_sep(uint32_t c){
    return c == 0x0Au || c == 0x0Du || c == 0x1Cu || c == 0x1Du || c == 0x1Eu || c == 0x85u || c == 0x2029u;
}
static int is_space_cls(uint8_t c){ return c == GAE_BC_WS || c == GAE_BC_S; }

static unsigned space_adv(const gae_fontset_t *fs){
    const gae_glyph_t *g = gae_fontset_glyph(fs, 0x20u, NULL);
    return g ? g->adv : fs->f[0]->space_adv;
}

static int has_base(const gae_engine_t *e, size_t i){ return gae_mark_base(e, i) >= 0; }

/* horizontal advance of logical index i as laid out */
static unsigned item_adv(const gae_layout_t *L, size_t i){
    const gae_engine_t *e = L->e;
    uint32_t cp = e->cp[i], g;
    if (e->form[i] == GAE_FORM_CONSUMED || e->lvl[i] == 0xFFu) return 0;
    if (e->ocls[i] == GAE_BC_S) return 4u * space_adv(L->fs);           /* TAB */
    if (E_MARK(e, i)) return has_base(e, i) ? 0u : gae_fontset_advance(L->fs, 0x25CCu);
    if (E_ZW(e, i)) return 0;
    if ((e->ocls[i] == GAE_BC_WS || e->ocls[i] == GAE_BC_B) && gae_ucd_line_break(cp) == GAE_LB_BK) return 0; /* LS, VT, FF */
    g = gae_glyph_for(e, i, L->o.digits);
    if (!g) return 0;
    return gae_fontset_advance(L->fs, g);
}

int gae_layout_begin(gae_layout_t *L, gae_engine_t *e, const gae_fontset_t *fs,
                     const char *utf8, size_t len, const gae_layout_opts_t *o){
    if (!L || !e || !fs || !fs->n || (!utf8 && len) || !o || !o->width) return GAE_E_ARG;
    L->e = e; L->fs = fs; L->text = utf8; L->len = len; L->o = *o;
    L->next_off = 0; L->para_off = 0; L->line_start = 0; L->loaded = 0;
    L->cont_level = -1; L->para_chunked = 0; L->lines = 0;
    return GAE_OK;
}

/* Load the next paragraph (or chunk). 1 = loaded, 0 = end of text. */
static int load_para(gae_layout_t *L){
    gae_engine_t *e = L->e;
    size_t pos = L->next_off, n = 0, start = pos;
    int ended_by_sep = 0, chunked = 0;
    gae_dir_t base;
    if (pos >= L->len && !(L->len == 0 && L->lines == 0)) return 0;
    if (L->len == 0 && L->lines > 0) return 0;
    while (pos < L->len) {
        uint32_t cp; int k = gae_utf8_next(L->text + pos, L->len - pos, &cp);
        size_t used = (k > 0) ? (size_t)k : (size_t)(k < 0 ? -k : 1);
        if (k <= 0) cp = 0xFFFDu;                                  /* lossy: U+FFFD */
        if (is_para_sep(cp)) {
            pos += used;
            if (cp == 0x0Du && pos < L->len && L->text[pos] == '\n') pos++;
            ended_by_sep = 1;
            break;
        }
        if (n == e->cap) { chunked = 1; break; }
        e->cp[n++] = cp; pos += used;
    }
    if (chunked) {
        /* cut after the last space in the second half, else before a grapheme start */
        size_t c = n, b = start, k2;
        while (c > n / 2 && e->cp[c - 1] != 0x20u) c--;
        if (c <= n / 2) { c = n; while (c > 1 && (gae_is_mark(e->cp[c]) || e->cp[c] == 0x200Du)) c--; }
        n = c;
        for (k2 = 0; k2 < n; k2++) {                                 /* byte offset of cut */
            uint32_t cp; int k = gae_utf8_next(L->text + b, L->len - b, &cp);
            b += (k > 0) ? (size_t)k : (size_t)(k < 0 ? -k : 1);
        }
        pos = b;
        e->chunked++;
    }
    (void)ended_by_sep;
    e->n = n;
    for (size_t i = 0; i < n; i++) { e->form[i] = 0; e->brk[i] = 0; }
    gae_shape(e, L->o.shape_flags);
    base = L->o.base;
    if (L->cont_level >= 0) base = (L->cont_level & 1) ? GAE_DIR_RTL : GAE_DIR_LTR;
    else if (base == GAE_DIR_AUTO_MAJORITY) base = gae_detect_dir(e->cp, n, 1);
    gae_bidi_paragraph(e, base);
    L->cont_level = chunked ? (int8_t)e->para_level : -1;
    gae_breaks(e);
    L->para_off = start; L->next_off = pos; L->line_start = 0; L->loaded = 1;
    L->para_chunked = (uint8_t)chunked;
    return 1;
}

/* ---- placement: shared by metrics, walking and drawing ---- */
static void place_line(gae_layout_t *L, const gae_line_t *ln, gae_placed_cb cb, void *user){
    gae_engine_t *e = L->e;
    const gae_fontset_t *fs = L->fs;
    const size_t s = ln->start, end = ln->end;
    size_t m, k, tw = end;
    unsigned pen = 0;
    const int gap = fs->f[0]->px <= 20 ? 1 : fs->f[0]->px / 16;
    if (end <= s) return;
    gae_bidi_line_l1(e, s, end);
    m = gae_bidi_line_order(e, s, end, e->aux);
    while (tw > s && (is_space_cls(e->ocls[tw - 1]) || item_adv(L, tw - 1) == 0) &&
           !E_MARK(e, tw - 1) && e->form[tw - 1] != GAE_FORM_CONSUMED) tw--;
    for (k = 0; k < m; k++) {                                     /* pass 1: pen x per item */
        size_t i = e->aux[k];
        e->idx[i] = (uint16_t)pen;
        if (i >= tw) continue;
        if (E_MARK(e, i) && has_base(e, i)) continue;
        pen += item_adv(L, i);
    }
    for (k = 0; k < m; k++) {                                     /* pass 2: glyphs */
        size_t i = e->aux[k];
        uint32_t g;
        gae_placed_t p;
        const gae_bfont_t *bf = NULL; const gae_glyph_t *bg = NULL;
        int bx, bw, btop, bbot, up = 0, down = 0;
        if (i >= tw) continue;
        if (e->form[i] == GAE_FORM_CONSUMED || e->lvl[i] == 0xFFu) continue;
        if (E_MARK(e, i) && has_base(e, i)) continue;    /* drawn with its base */
        if (E_MARK(e, i)) g = 0x25CCu;                    /* orphan mark: dotted circle */
        else {
            if (E_ZW(e, i) || e->ocls[i] == GAE_BC_S || e->ocls[i] == GAE_BC_WS) continue;
            g = gae_glyph_for(e, i, L->o.digits);
            if (!g) continue;
        }
        bg = gae_fontset_glyph(fs, g, &bf);
        p.cp = g; p.font = bf; p.g = bg; p.logical = (uint16_t)i; p.is_mark = 0;
        if (bg) {
            p.x = (int16_t)(ln->x + (int)e->idx[i] + bg->x); p.y = (int16_t)(-bg->y);
            p.w = bg->w; p.h = bg->h;
            bx = p.x; bw = bg->w; btop = bg->y; bbot = bg->y - (int)bg->h;
        } else {                                                  /* missing glyph box */
            unsigned a = gae_fontset_advance(fs, g);
            p.w = (uint16_t)(a > 2 ? a - 2 : 1); p.h = (uint16_t)(fs->f[0]->px * 7u / 10u);
            p.x = (int16_t)(ln->x + (int)e->idx[i] + 1); p.y = (int16_t)(-(int)p.h);
            bx = p.x; bw = p.w; btop = p.h; bbot = 0;
        }
        if (bw == 0) { bw = (int)item_adv(L, i); bx = ln->x + (int)e->idx[i]; }
        if (bbot > 0) bbot = 0;
        cb(user, &p);
        /* marks of this base (logically after it), stacked away from the base */
        for (size_t t = (E_MARK(e, i) ? i : i + 1); t < end; t++) {
            const gae_bfont_t *mf; const gae_glyph_t *mg; uint32_t mcp; int below;
            if (t != i) {
                if (e->form[t] == GAE_FORM_CONSUMED) continue;
                if (!E_MARK(e, t)) break;
                if (gae_mark_base(e, t) != (long)i) break;
            }
            mcp = gae_glyph_for(e, t, GAE_DIGITS_KEEP);
            if (!mcp) continue;
            mg = gae_fontset_glyph(fs, mcp, &mf);
            if (!mg || !mg->h) continue;
            below = (mg->flags & GAE_GF_MARK_BELOW) != 0;
            p.cp = mcp; p.font = mf; p.g = mg; p.logical = (uint16_t)t; p.is_mark = 1;
            p.w = mg->w; p.h = mg->h;
            p.x = (int16_t)(bx + (bw - (int)mg->w) / 2);
            if (below) { p.y = (int16_t)(-bbot + gap + down); down += mg->h + gap; }
            else       { p.y = (int16_t)(-(btop + gap + up + (int)mg->h)); up += mg->h + gap; }
            cb(user, &p);
        }
    }
}

typedef struct { int asc, desc, x0, x1; } metrics_t;
static void metrics_cb(void *u, const gae_placed_t *p){
    metrics_t *mt = (metrics_t *)u;
    if (-p->y > mt->asc) mt->asc = -p->y;
    if (p->y + (int)p->h > mt->desc) mt->desc = p->y + (int)p->h;
    if (p->w && p->x < mt->x0) mt->x0 = p->x;
    if (p->w && p->x + (int)p->w > mt->x1) mt->x1 = p->x + (int)p->w;
}

int gae_layout_next(gae_layout_t *L, gae_line_t *ln){
    gae_engine_t *e;
    size_t s, n, i, end, cand = 0, last_ink;
    unsigned long w_all = 0, w_ink = 0;
    int emergency = 0;
    metrics_t mt;
    if (!L || !ln) return GAE_E_ARG;
    e = L->e;
    if (!L->loaded || (L->line_start >= e->n && e->n > 0)) {
        if (!load_para(L)) return 0;
    } else if (e->n == 0 && L->line_start > 0) {
        if (!load_para(L)) return 0;
    }
    s = L->line_start; n = e->n; end = n;
    for (i = s; i < n; i++) {
        unsigned a;
        if (i > s && (e->brk[i] & GAE_BRK_MANDATORY)) { end = i; break; }
        if (i > s && (e->brk[i] & GAE_BRK_LINE)) cand = i;
        a = item_adv(L, i);
        if (!is_space_cls(e->ocls[i]) && a) {
            if (w_all + a > L->o.width && i > s) {
                if (cand > s) end = cand;
                else {                                        /* emergency: grapheme boundary */
                    size_t g = i;
                    while (g > s && !(e->brk[g] & GAE_BRK_GRAPHEME)) g--;
                    if (g == s) { g = i + 1; while (g < n && !(e->brk[g] & GAE_BRK_GRAPHEME)) g++; }
                    end = g; emergency = 1;
                }
                break;
            }
            w_ink = w_all + a;
        }
        w_all += a;
    }
    /* exact ink width of [s,end) without trailing spaces */
    w_all = 0; w_ink = 0; last_ink = s;
    for (i = s; i < end; i++) {
        unsigned a = item_adv(L, i);
        w_all += a;
        if (!is_space_cls(e->ocls[i]) && a) { w_ink = w_all; last_ink = i; }
    }
    (void)last_ink;
    ln->para_off = L->para_off; ln->start = (uint16_t)s; ln->end = (uint16_t)end;
    ln->width = (uint16_t)(w_ink > 0xFFFFu ? 0xFFFFu : w_ink);
    ln->level = e->para_level;
    ln->flags = (uint8_t)((end >= n ? GAE_LINE_PARA_END : 0) | (emergency ? GAE_LINE_EMERGENCY : 0) |
                          (L->para_chunked ? GAE_LINE_CHUNKED : 0));
    {
        int W = L->o.width, w = (int)ln->width, rtl = e->para_level & 1;
        switch (L->o.align) {
        case GAE_ALIGN_END:    ln->x = (int16_t)(rtl ? 0 : W - w); break;
        case GAE_ALIGN_CENTER: ln->x = (int16_t)((W - w) / 2); break;
        case GAE_ALIGN_LEFT:   ln->x = 0; break;
        case GAE_ALIGN_RIGHT:  ln->x = (int16_t)(W - w); break;
        default:               ln->x = (int16_t)(rtl ? W - w : 0); break;
        }
    }
    mt.asc = 0; mt.desc = 0; mt.x0 = 0x7FFF; mt.x1 = -0x7FFF;
    place_line(L, ln, metrics_cb, &mt);
    /* keep ink that overhangs its advance (bearings, wide marks) inside the box */
    if (mt.x1 > mt.x0) {
        int W = L->o.width;
        if (mt.x1 > W && mt.x0 - (mt.x1 - W) >= 0) ln->x = (int16_t)(ln->x - (mt.x1 - W));
        else if (mt.x0 < 0 && mt.x1 - mt.x0 <= W) ln->x = (int16_t)(ln->x - mt.x0);
    }
    if (L->o.uniform) {
        if (mt.asc < L->fs->ascent) mt.asc = L->fs->ascent;
        if (mt.desc < L->fs->descent) mt.desc = L->fs->descent;
    }
    if (mt.asc > 255) mt.asc = 255;
    if (mt.desc > 255) mt.desc = 255;
    ln->asc = (uint8_t)mt.asc; ln->desc = (uint8_t)mt.desc;
    ln->height = (uint8_t)((mt.asc + mt.desc + L->fs->line_gap) > 255 ? 255 : (mt.asc + mt.desc + L->fs->line_gap));
    L->line_start = end;
    if (n == 0) L->line_start = 1;                    /* empty paragraph: one empty line */
    L->lines++;
    return 1;
}

int gae_layout_walk(gae_layout_t *L, const gae_line_t *ln, gae_placed_cb cb, void *user){
    if (!L || !ln || !cb) return GAE_E_ARG;
    if (ln->para_off != L->para_off) return GAE_E_STATE;   /* only the current paragraph */
    place_line(L, ln, cb, user);
    return GAE_OK;
}

typedef struct { gae_surface_t *s; int x, y; uint8_t ink; } draw_ctx_t;
static void draw_cb(void *u, const gae_placed_t *p){
    draw_ctx_t *d = (draw_ctx_t *)u;
    if (p->g && p->font) gae_draw_glyph(d->s, p->font, p->g, d->x + p->x, d->y + p->y, d->ink);
    else gae_surface_rect(d->s, d->x + p->x, d->y + p->y, p->w, p->h, d->ink);
}

int gae_layout_draw(gae_layout_t *L, const gae_line_t *ln, gae_surface_t *s, int x, int y, uint8_t ink){
    draw_ctx_t d;
    if (!s) return GAE_E_ARG;
    d.s = s; d.x = x; d.y = y + ln->asc; d.ink = ink;
    return gae_layout_walk(L, ln, draw_cb, &d);
}

long gae_text_box(gae_engine_t *e, const gae_fontset_t *fs, const char *utf8, size_t len,
                  const gae_layout_opts_t *o, gae_surface_t *s, int x, int y, int h,
                  long scroll, uint8_t ink, uint32_t *nlines){
    gae_layout_t L; gae_line_t ln; long ty = 0; int r;
    int16_t c0 = 0, c1 = 0, c2 = 0, c3 = 0;
    if ((r = gae_layout_begin(&L, e, fs, utf8, len, o)) != GAE_OK) return r;
    if (s) {
        c0 = s->cx0; c1 = s->cy0; c2 = s->cx1; c3 = s->cy1;
        gae_surface_clip(s, x > c0 ? x : c0, y > c1 ? y : c1, (x + o->width) < c2 ? x + o->width : c2, (y + h) < c3 ? y + h : c3);
    }
    while ((r = gae_layout_next(&L, &ln)) == 1) {
        long top = ty - scroll;
        if (s && top + ln.height > 0 && top < h) gae_layout_draw(&L, &ln, s, x, y + (int)top, ink);
        ty += ln.height;
    }
    if (s) { s->cx0 = c0; s->cy0 = c1; s->cx1 = c2; s->cy1 = c3; }
    if (nlines) *nlines = L.lines;
    return r < 0 ? r : ty;
}

long gae_text_width(gae_engine_t *e, const gae_fontset_t *fs, const char *utf8, size_t len, gae_dir_t base){
    gae_layout_t L; gae_line_t ln; gae_layout_opts_t o; long w = 0; int r;
    o.base = base; o.align = GAE_ALIGN_START; o.digits = GAE_DIGITS_KEEP; o.shape_flags = 0;
    o.uniform = 0; o.width = 0xFFFFu;
    if ((r = gae_layout_begin(&L, e, fs, utf8, len, &o)) != GAE_OK) return r;
    while ((r = gae_layout_next(&L, &ln)) == 1) if (ln.width > w) w = ln.width;
    return r < 0 ? r : w;
}
