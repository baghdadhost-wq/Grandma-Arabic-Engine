/* Engine arena, Arabic joining (ArabicShaping.txt), lam-alef ligatures,
 * glyph selection (L4 mirroring, digit substitution), one-shot UTF-8 visual. */
#include "gae_unicode.h"
/* after gae_bidi_paragraph() e->ocls holds each code point's Bidi_Class:
 * use it instead of a fresh table lookup (marks = NSM, zero width = NSM/BN/B/explicit) */
#define E_MARK(e, i) ((e)->ocls[i] == GAE_BC_NSM)
#define E_ZW(e, i)   (gae_cls_zero_width((e)->ocls[i]))

#define FORM_CONSUMED GAE_FORM_CONSUMED

static size_t align8(size_t v){ return (v + 7u) & ~(size_t)7u; }

int gae_engine_init(gae_engine_t *e, void *arena, size_t bytes){
    uint8_t *p, *end;
    size_t cap;
    if (!e || !arena) return GAE_E_ARG;
    p = (uint8_t *)(((uintptr_t)arena + 7u) & ~(uintptr_t)7u);
    end = (uint8_t *)arena + bytes;
    if (p + GAE_ENGINE_FIXED_BYTES >= end) return GAE_E_ARG;
    cap = (size_t)(end - p - GAE_ENGINE_FIXED_BYTES) / GAE_ENGINE_BYTES_PER_CP;
    while (cap > 16 && align8(cap * 4) + 3 * align8(cap * 2) + 4 * align8(cap) + GAE_ENGINE_FIXED_BYTES > (size_t)(end - p)) cap--;
    if (cap < 16) return GAE_E_ARG;
    if (cap > 0xFFF0u) cap = 0xFFF0u;          /* indices are stored in uint16_t */
    e->cp = (uint32_t *)p;           p += align8(cap * 4);
    e->form = (uint16_t *)p;         p += align8(cap * 2);
    e->idx = (uint16_t *)p;          p += align8(cap * 2);
    e->aux = (uint16_t *)p;          p += align8(cap * 2);
    e->bstack = (uint16_t *)p;       p += align8(2 * 63 * 2);
    e->dstack = (uint16_t *)p;       p += align8(130 * 2);
    e->ocls = p;                     p += align8(cap);
    e->cls = p;                      p += align8(cap);
    e->lvl = p;                      p += align8(cap);
    e->brk = p;                      p += align8(cap);
    e->cap = cap; e->n = 0; e->para_level = 0; e->flags = 0; e->chunked = 0;
    return (p <= end) ? GAE_OK : GAE_E_ARG;
}

size_t gae_engine_capacity(const gae_engine_t *e){ return e ? e->cap : 0; }

int gae_engine_load(gae_engine_t *e, const uint32_t *cps, size_t n){
    if (!e || (!cps && n)) return GAE_E_ARG;
    if (n > e->cap) return GAE_E_RANGE;
    for (size_t i = 0; i < n; i++) { e->cp[i] = cps[i]; e->form[i] = 0; e->brk[i] = 0; }
    e->n = n;
    return GAE_OK;
}

int gae_is_mark(uint32_t cp){ return gae_ucd_bidi_class(cp) == GAE_BC_NSM; }

int gae_is_zero_width(uint32_t cp){
    uint8_t c = gae_ucd_bidi_class(cp);
    if (c == GAE_BC_NSM || c == GAE_BC_BN || c == GAE_BC_B) return 1;
    if (c >= GAE_BC_LRE && c <= GAE_BC_PDI) return 1;
    return 0;
}

static int joins_left(uint8_t jt){ return jt == GAE_JT_D || jt == GAE_JT_L || jt == GAE_JT_C; }
static int joins_right(uint8_t jt){ return jt == GAE_JT_D || jt == GAE_JT_R || jt == GAE_JT_C; }
static int is_lamalef_alef(uint32_t c){ return c == 0x0622u || c == 0x0623u || c == 0x0625u || c == 0x0627u; }

int gae_shape(gae_engine_t *e, unsigned flags){
    size_t n;
    uint8_t *jt;
    if (!e) return GAE_E_ARG;
    n = e->n;
    jt = e->cls;                           /* scratch: joining types (bidi runs later) */
    for (size_t i = 0; i < n; i++) { jt[i] = gae_ucd_joining_type(e->cp[i]); e->form[i] = 0; }
    for (size_t i = 0; i < n; i++) {
        long p = -1, q = -1;
        int jp, jn, pos; uint16_t f;
        uint8_t t = jt[i];
        if (t == GAE_JT_T || t == GAE_JT_U || t == GAE_JT_C) continue;
        if (e->form[i] == FORM_CONSUMED) continue;
        for (long j = (long)i - 1; j >= 0; j--) if (jt[j] != GAE_JT_T) { p = j; break; }
        for (size_t j = i + 1; j < n; j++) if (jt[j] != GAE_JT_T) { q = (long)j; break; }
        jp = (p >= 0 && joins_left(jt[p]) && joins_right(t));
        jn = (q >= 0 && joins_left(t) && joins_right(jt[q]));
        /* optional Allah ligature: isolated word ا ل ل ه without marks */
        if ((flags & GAE_SHAPE_LIG_ALLAH) && e->cp[i] == 0x0627u && i + 3 < n &&
            e->cp[i + 1] == 0x0644u && e->cp[i + 2] == 0x0644u && e->cp[i + 3] == 0x0647u && !jp) {
            long r = -1;
            for (size_t j = i + 4; j < n; j++) if (jt[j] != GAE_JT_T) { r = (long)j; break; }
            if (!(r >= 0 && joins_right(jt[r])) && (r < 0 || (size_t)r == i + 4)) {
                e->form[i] = 0xFDF2u;
                e->form[i + 1] = e->form[i + 2] = e->form[i + 3] = FORM_CONSUMED;
                i += 3;
                continue;
            }
        }
        /* lam-alef: lam that joins to a following alef variant */
        if (!(flags & GAE_SHAPE_NO_LAMALEF) && e->cp[i] == 0x0644u && jn && is_lamalef_alef(e->cp[q])) {
            uint16_t lig = gae_ucd_lamalef(e->cp[q], jp);
            if (lig) { e->form[i] = lig; e->form[q] = FORM_CONSUMED; continue; }
        }
        if (t == GAE_JT_D) pos = (jp && jn) ? 3 : jp ? 1 : jn ? 2 : 0;
        else if (t == GAE_JT_R) pos = jp ? 1 : 0;
        else pos = jn ? 2 : 0;                       /* GAE_JT_L */
        f = gae_ucd_form(e->cp[i], pos);
        if (!f && pos == 3) f = gae_ucd_form(e->cp[i], 1);
        if (!f && pos == 2) f = gae_ucd_form(e->cp[i], 0);
        if (!f) f = gae_ucd_form(e->cp[i], 0);
        e->form[i] = f;                              /* 0 = draw base code point */
    }
    return GAE_OK;
}

uint32_t gae_glyph_for(const gae_engine_t *e, size_t i, int digits){
    uint32_t g = e->cp[i];
    uint16_t f = e->form[i];
    if (f == FORM_CONSUMED) return 0;
    if (e->lvl[i] == 0xFFu) return 0;            /* removed by X9 (BN, embeddings) */
    if (f) g = f;
    else {
        uint8_t c = e->ocls[i];
        if (c >= GAE_BC_LRE && c <= GAE_BC_PDI) return 0;  /* explicit formatting */
        if (c == GAE_BC_B) return 0;
        if (e->lvl[i] & 1u) g = gae_ucd_mirror(g);      /* L4 */
    }
    switch (digits) {
    case GAE_DIGITS_ARABIC_INDIC: if (g >= '0' && g <= '9') g = 0x0660u + (g - '0'); break;
    case GAE_DIGITS_PERSIAN:      if (g >= '0' && g <= '9') g = 0x06F0u + (g - '0'); break;
    case GAE_DIGITS_WESTERN:
        if (g >= 0x0660u && g <= 0x0669u) g = '0' + (g - 0x0660u);
        else if (g >= 0x06F0u && g <= 0x06F9u) g = '0' + (g - 0x06F0u);
        break;
    default: break;
    }
    return g;
}

/* paragraph separators per UAX #9 class B (CR LF handled as one) */
static int is_para_sep(uint32_t c){ return c == 0x0Au || c == 0x0Du || c == 0x1Cu || c == 0x1Du ||
                                          c == 0x1Eu || c == 0x85u || c == 0x2029u; }

long gae_mark_base(const gae_engine_t *e, size_t t){
    for (size_t j = t; j-- > 0;) {
        if (e->form[j] == FORM_CONSUMED) continue;          /* alef inside lam-alef */
        if (E_MARK(e, j)) continue;
        if (e->lvl[j] == 0xFFu) return -1;                  /* removed char: no base */
        if (E_ZW(e, j)) return -1;
        return (long)j;
    }
    return -1;
}

static int emit(uint32_t g, char *out, size_t cap, size_t *o){
    size_t w = gae_utf8_put(g, out + *o, cap - *o);
    if (!w) return GAE_E_BUFFER;
    *o += w;
    return GAE_OK;
}
typedef struct { char *out; size_t cap, *o; } sink_utf8_t;
static int put_utf8(void *u, uint32_t g){ sink_utf8_t *k = (sink_utf8_t *)u; return emit(g, k->out, k->cap, k->o); }

int gae_engine_emit_line(gae_engine_t *e, size_t s, size_t end, int digits,
                         int (*put)(void *user, uint32_t glyph_cp), void *user){
    size_t m, k;
    if (!e || !put || end > e->n || s > end) return GAE_E_ARG;
    gae_bidi_line_l1(e, s, end);
    m = gae_bidi_line_order(e, s, end, e->aux);
    for (k = 0; k < m; k++) {
        size_t li = e->aux[k];
        uint32_t g = gae_glyph_for(e, li, digits);
        int r;
        if (!g) continue;
        /* In an RTL run, L2 reversal puts a base's marks before it. For an LTR
         * drawing order we emit each mark right after its base instead. */
        if (E_MARK(e, li) && (e->lvl[li] & 1u)) {
            long b = gae_mark_base(e, li);
            if (b >= (long)s && (e->lvl[b] & 1u) && gae_glyph_for(e, (size_t)b, digits)) continue;
        }
        if ((r = put(user, g)) != GAE_OK) return r;
        if ((e->lvl[li] & 1u) && !E_MARK(e, li)) {
            for (size_t t = li + 1; t < end; t++) {
                uint32_t mg;
                if (e->form[t] == FORM_CONSUMED) continue;
                if (!E_MARK(e, t)) break;
                if (!(e->lvl[t] & 1u)) continue;
                mg = gae_glyph_for(e, t, digits);
                if (mg && (r = put(user, mg)) != GAE_OK) return r;
            }
        }
    }
    return GAE_OK;
}

int gae_engine_visual_utf8(gae_engine_t *e, const char *in, size_t in_len, gae_dir_t base,
                           unsigned shape_flags, int digits, char *out, size_t out_cap,
                           size_t *out_len){
    size_t pos = 0, o = 0;
    sink_utf8_t so;
    so.out = out; so.cap = out_cap; so.o = &o;
    if (out_len) *out_len = 0;
    if (!e || (!in && in_len) || (!out && out_cap)) return GAE_E_ARG;
    while (pos < in_len) {
        size_t n = 0, used = pos, sep_bytes = 0, nsep = 0;
        uint32_t sep[2];
        while (used < in_len) {
            uint32_t cp; int k = gae_utf8_next(in + used, in_len - used, &cp);
            if (k <= 0) return GAE_E_UTF8;
            if (is_para_sep(cp)) {
                sep[nsep++] = cp; sep_bytes = (size_t)k;
                if (cp == 0x0Du && used + 1 < in_len && in[used + 1] == '\n') { sep[nsep++] = 0x0Au; sep_bytes++; }
                break;
            }
            if (n >= e->cap) return GAE_E_RANGE;
            e->cp[n++] = cp; used += (size_t)k;
        }
        e->n = n;
        gae_shape(e, shape_flags);
        gae_bidi_paragraph(e, base);
        {
            int r = gae_engine_emit_line(e, 0, n, digits, put_utf8, &so);
            if (r != GAE_OK) return r;
        }
        for (size_t s = 0; s < nsep; s++) {
            int r = emit(sep[s], out, out_cap, &o);
            if (r != GAE_OK) return r;
        }
        pos = used + sep_bytes;
    }
    if (out_len) *out_len = o;
    return GAE_OK;
}

gae_dir_t gae_detect_dir(const uint32_t *cp, size_t n, int majority){
    size_t l = 0, r = 0;
    for (size_t i = 0; i < n; i++) {
        uint8_t c = gae_ucd_bidi_class(cp[i]);
        if (c == GAE_BC_L) l++;
        else if (c == GAE_BC_R || c == GAE_BC_AL) r++;
        else continue;
        if (!majority) return r ? GAE_DIR_RTL : GAE_DIR_LTR;
    }
    if (!l && !r) return GAE_DIR_LTR;
    return (r >= l) ? GAE_DIR_RTL : GAE_DIR_LTR;
}
