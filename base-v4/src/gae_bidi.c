/* Unicode Bidirectional Algorithm (UAX #9, Unicode 15.1) - full implementation:
 * P2-P3, X1-X10 (embeddings, overrides, isolates, isolating run sequences),
 * W1-W7, N0 (paired brackets, BD16), N1-N2, I1-I2, L1, L2. L4 mirroring is
 * applied when glyphs are produced (gae_glyph_for). No heap, no statics:
 * all state lives in the caller's gae_engine_t arena. */
#include "gae_unicode.h"

#define MAX_DEPTH 125
#define OV_NONE 0u
#define OV_L    1u
#define OV_R    2u
#define DS(level, ov, iso) ((uint16_t)((level) | ((ov) << 7) | ((iso) << 9)))
#define DS_LEVEL(v) ((unsigned)((v) & 0x7Fu))
#define DS_OV(v)    ((unsigned)(((v) >> 7) & 3u))
#define DS_ISO(v)   ((unsigned)(((v) >> 9) & 1u))
#define NONE16 0xFFFFu
#define LVL_REMOVED 0xFFu

static int is_iso_init(uint8_t c){ return c == GAE_BC_LRI || c == GAE_BC_RLI || c == GAE_BC_FSI; }
static int is_removed(uint8_t c){
    return c == GAE_BC_RLE || c == GAE_BC_LRE || c == GAE_BC_RLO || c == GAE_BC_LRO ||
           c == GAE_BC_PDF || c == GAE_BC_BN;
}
static int is_ni(uint8_t c){
    return c == GAE_BC_B || c == GAE_BC_S || c == GAE_BC_WS || c == GAE_BC_ON ||
           c == GAE_BC_LRI || c == GAE_BC_RLI || c == GAE_BC_FSI || c == GAE_BC_PDI;
}
/* P2/P3: first strong type in [from,to), skipping isolate content.
 * stop_at_pdi: stop at a PDI that closes the isolate being examined (FSI). */
static int first_strong(const uint8_t *cls, size_t from, size_t to, int stop_at_pdi){
    unsigned depth = 0;
    for (size_t i = from; i < to; i++) {
        uint8_t c = cls[i];
        if (is_iso_init(c)) depth++;
        else if (c == GAE_BC_PDI) { if (depth) depth--; else if (stop_at_pdi) return -1; }
        else if (c == GAE_BC_B) return -1;
        else if (!depth) {
            if (c == GAE_BC_L) return 0;
            if (c == GAE_BC_R || c == GAE_BC_AL) return 1;
        }
    }
    return -1;
}
/* BD9 matching PDI for the isolate initiator at i, or -1 */
static long match_pdi(const uint8_t *ocls, size_t n, size_t i){
    unsigned depth = 0;
    for (size_t j = i + 1; j < n; j++) {
        uint8_t c = ocls[j];
        if (is_iso_init(c)) depth++;
        else if (c == GAE_BC_PDI) { if (!depth) return (long)j; depth--; }
        else if (c == GAE_BC_B) return -1;
    }
    return -1;
}
static int pdi_is_matched(const uint8_t *ocls, size_t p){
    unsigned depth = 0;
    for (size_t j = p; j-- > 0;) {
        uint8_t c = ocls[j];
        if (c == GAE_BC_PDI) depth++;
        else if (is_iso_init(c)) { if (!depth) return 1; depth--; }
        else if (c == GAE_BC_B) return 0;
    }
    return 0;
}
static uint32_t canon_bracket(uint32_t c){
    if (c == 0x2329u) return 0x3008u;
    if (c == 0x232Au) return 0x3009u;
    return c;
}
static uint8_t strong_of(uint8_t c){        /* for N0/N1: EN and AN act as R */
    if (c == GAE_BC_L) return GAE_BC_L;
    if (c == GAE_BC_R || c == GAE_BC_AL || c == GAE_BC_EN || c == GAE_BC_AN) return GAE_BC_R;
    return GAE_BC_ON;
}

/* Resolve W1-I2 for one isolating run sequence (indices in e->idx[0..len)). */
static void resolve_sequence(gae_engine_t *e, size_t len, uint8_t sos, uint8_t eos, int use_brackets){
    uint16_t *s = e->idx;
    uint8_t *cls = e->cls;
    const uint8_t level = e->lvl[s[0]];
    const uint8_t edir = (level & 1u) ? GAE_BC_R : GAE_BC_L;
    size_t k;
    /* W1 */
    for (k = 0; k < len; k++) {
        if (cls[s[k]] != GAE_BC_NSM) continue;
        if (k == 0) cls[s[k]] = sos;
        else {
            uint8_t p = cls[s[k - 1]];
            cls[s[k]] = (is_iso_init(p) || p == GAE_BC_PDI) ? GAE_BC_ON : p;
        }
    }
    /* W2 + W3 */
    {
        uint8_t last = sos;
        for (k = 0; k < len; k++) {
            uint8_t c = cls[s[k]];
            if (c == GAE_BC_L || c == GAE_BC_R || c == GAE_BC_AL) last = c;
            else if (c == GAE_BC_EN && last == GAE_BC_AL) cls[s[k]] = GAE_BC_AN;
        }
        for (k = 0; k < len; k++) if (cls[s[k]] == GAE_BC_AL) cls[s[k]] = GAE_BC_R;
    }
    /* W4 */
    for (k = 1; k + 1 < len; k++) {
        uint8_t c = cls[s[k]], p = cls[s[k - 1]], nx = cls[s[k + 1]];
        if (c == GAE_BC_ES && p == GAE_BC_EN && nx == GAE_BC_EN) cls[s[k]] = GAE_BC_EN;
        else if (c == GAE_BC_CS && p == nx && (p == GAE_BC_EN || p == GAE_BC_AN)) cls[s[k]] = p;
    }
    /* W5 */
    for (k = 0; k < len;) {
        size_t j;
        if (cls[s[k]] != GAE_BC_ET) { k++; continue; }
        j = k; while (j < len && cls[s[j]] == GAE_BC_ET) j++;
        if ((k > 0 && cls[s[k - 1]] == GAE_BC_EN) || (j < len && cls[s[j]] == GAE_BC_EN))
            for (size_t t = k; t < j; t++) cls[s[t]] = GAE_BC_EN;
        k = j;
    }
    /* W6 */
    for (k = 0; k < len; k++) {
        uint8_t c = cls[s[k]];
        if (c == GAE_BC_ES || c == GAE_BC_ET || c == GAE_BC_CS) cls[s[k]] = GAE_BC_ON;
    }
    /* W7 */
    {
        uint8_t last = sos;
        for (k = 0; k < len; k++) {
            uint8_t c = cls[s[k]];
            if (c == GAE_BC_L || c == GAE_BC_R) last = c;
            else if (c == GAE_BC_EN && last == GAE_BC_L) cls[s[k]] = GAE_BC_L;
        }
    }
    /* N0: paired brackets (BD16 into aux, keyed by opening sequence position) */
    if (use_brackets) {
        uint16_t *aux = e->aux, *st = e->bstack;   /* st: pairs of (bracket cp, seq pos) */
        unsigned sp = 0; int found = 0;
        for (k = 0; k < len; k++) aux[k] = NONE16;
        for (k = 0; k < len; k++) {
            uint32_t cp = e->cp[s[k]], pair = 0; int t;
            if (cls[s[k]] != GAE_BC_ON) continue;
            t = gae_ucd_bracket(cp, &pair);
            if (t == 1) {
                if (sp >= 63) break;                    /* BD16: stop on overflow */
                st[2 * sp] = (uint16_t)canon_bracket(pair); st[2 * sp + 1] = (uint16_t)k; sp++;
            } else if (t == 2) {
                uint32_t c = canon_bracket(cp);
                for (unsigned q = sp; q-- > 0;) {
                    if (st[2 * q] == c) { aux[st[2 * q + 1]] = (uint16_t)k; sp = q; found = 1; break; }
                }
            }
        }
        if (found) {
            for (k = 0; k < len; k++) {
                size_t c, t; int has_e = 0, has_o = 0; uint8_t nt;
                if (aux[k] == NONE16) continue;
                c = aux[k];
                for (t = k + 1; t < c; t++) {
                    uint8_t st2 = strong_of(cls[s[t]]);
                    if (st2 == edir) { has_e = 1; break; }
                    if (st2 != GAE_BC_ON) has_o = 1;
                }
                if (has_e) nt = edir;
                else if (has_o) {
                    uint8_t prev = sos;
                    for (t = k; t-- > 0;) { uint8_t st2 = strong_of(cls[s[t]]); if (st2 != GAE_BC_ON) { prev = st2; break; } }
                    nt = (prev != edir) ? prev : edir;
                } else continue;
                cls[s[k]] = nt; cls[s[c]] = nt;
                for (t = k + 1; t < len && e->ocls[s[t]] == GAE_BC_NSM; t++) cls[s[t]] = nt;
                for (t = c + 1; t < len && e->ocls[s[t]] == GAE_BC_NSM; t++) cls[s[t]] = nt;
            }
        }
    }
    /* N1 + N2 */
    for (k = 0; k < len;) {
        size_t j; uint8_t before, after, v;
        if (!is_ni(cls[s[k]])) { k++; continue; }
        j = k; while (j < len && is_ni(cls[s[j]])) j++;
        before = k ? strong_of(cls[s[k - 1]]) : sos;
        after = (j < len) ? strong_of(cls[s[j]]) : eos;
        v = (before == after) ? before : edir;
        for (size_t t = k; t < j; t++) cls[s[t]] = v;
        k = j;
    }
}

int gae_bidi_resolve(gae_engine_t *e, size_t n, int para_level, int use_brackets){
    const uint8_t *ocls;
    uint8_t *cls, *lvl;
    uint16_t *ds;
    unsigned sp, ovf_iso = 0, ovf_emb = 0, valid_iso = 0;
    uint8_t pl;
    size_t i;
    if (!e) return GAE_E_ARG;
    if (n > e->cap) return GAE_E_RANGE;
    ocls = e->ocls; cls = e->cls; lvl = e->lvl; ds = e->dstack;
    if (para_level < 0) { int f = first_strong(ocls, 0, n, 0); pl = (uint8_t)(f == 1 ? 1 : 0); }
    else pl = (uint8_t)(para_level & 1);
    e->para_level = pl;
    /* X1-X8 */
    ds[0] = DS(pl, OV_NONE, 0); sp = 1;
    for (i = 0; i < n; i++) {
        uint8_t c = ocls[i];
        uint16_t top = ds[sp - 1];
        unsigned cur = DS_LEVEL(top), ov = DS_OV(top);
        cls[i] = c;
        switch (c) {
        case GAE_BC_RLE: case GAE_BC_LRE: case GAE_BC_RLO: case GAE_BC_LRO: {
            int rtl = (c == GAE_BC_RLE || c == GAE_BC_RLO);
            unsigned nl = rtl ? ((cur + 1u) | 1u) : ((cur + 2u) & ~1u);
            lvl[i] = (uint8_t)cur;
            if (nl <= MAX_DEPTH && !ovf_iso && !ovf_emb)
                ds[sp++] = DS(nl, c == GAE_BC_RLO ? OV_R : c == GAE_BC_LRO ? OV_L : OV_NONE, 0);
            else if (!ovf_iso) ovf_emb++;
            break; }
        case GAE_BC_RLI: case GAE_BC_LRI: case GAE_BC_FSI: {
            int rtl = (c == GAE_BC_RLI);
            unsigned nl;
            lvl[i] = (uint8_t)cur;
            if (ov) cls[i] = (ov == OV_L) ? GAE_BC_L : GAE_BC_R;
            if (c == GAE_BC_FSI) rtl = (first_strong(ocls, i + 1, n, 1) == 1);
            nl = rtl ? ((cur + 1u) | 1u) : ((cur + 2u) & ~1u);
            if (nl <= MAX_DEPTH && !ovf_iso && !ovf_emb) { valid_iso++; ds[sp++] = DS(nl, OV_NONE, 1); }
            else ovf_iso++;
            break; }
        case GAE_BC_PDI:
            if (ovf_iso) ovf_iso--;
            else if (valid_iso) {
                ovf_emb = 0;
                while (!DS_ISO(ds[sp - 1])) sp--;
                sp--; valid_iso--;
            }
            top = ds[sp - 1];
            lvl[i] = (uint8_t)DS_LEVEL(top);
            if (DS_OV(top)) cls[i] = (DS_OV(top) == OV_L) ? GAE_BC_L : GAE_BC_R;
            break;
        case GAE_BC_PDF:
            lvl[i] = (uint8_t)cur;
            if (ovf_iso) {}
            else if (ovf_emb) ovf_emb--;
            else if (!DS_ISO(top) && sp >= 2) sp--;
            break;
        case GAE_BC_B:
            lvl[i] = pl;
            break;
        case GAE_BC_BN:
            lvl[i] = (uint8_t)cur;
            break;
        default:
            lvl[i] = (uint8_t)cur;
            if (ov) cls[i] = (ov == OV_L) ? GAE_BC_L : GAE_BC_R;
            break;
        }
    }
    /* X10: isolating run sequences */
    for (i = 0; i < n; i++) {
        size_t len = 0, j, last, pv; uint8_t L, plv, nlv, sos, eos;
        long m;
        if (is_removed(ocls[i])) continue;
        /* is i the start of a level run? */
        pv = i; while (pv > 0 && is_removed(ocls[pv - 1])) pv--;
        if (pv > 0 && lvl[pv - 1] == lvl[i]) continue;
        if (ocls[i] == GAE_BC_PDI && pdi_is_matched(ocls, i)) continue;
        j = i;
        for (;;) {
            size_t k = j; last = j;
            while (k < n) {
                if (is_removed(ocls[k])) { k++; continue; }
                if (lvl[k] != lvl[j]) break;
                e->idx[len++] = (uint16_t)k; last = k; k++;
            }
            if (is_iso_init(ocls[last]) && (m = match_pdi(ocls, n, last)) >= 0) { j = (size_t)m; continue; }
            break;
        }
        L = lvl[e->idx[0]];
        plv = (pv > 0) ? lvl[pv - 1] : pl;
        if (is_iso_init(ocls[last])) nlv = pl;
        else {
            size_t nx = last + 1; while (nx < n && is_removed(ocls[nx])) nx++;
            nlv = (nx < n) ? lvl[nx] : pl;
        }
        sos = ((L > plv ? L : plv) & 1u) ? GAE_BC_R : GAE_BC_L;
        eos = ((L > nlv ? L : nlv) & 1u) ? GAE_BC_R : GAE_BC_L;
        resolve_sequence(e, len, sos, eos, use_brackets);
    }
    /* I1 + I2: applied after every sequence is resolved, so that level-run
     * detection above always sees the explicit (X1-X8) embedding levels. */
    for (i = 0; i < n; i++) {
        uint8_t c = cls[i], lv = lvl[i];
        if (is_removed(ocls[i])) { lvl[i] = LVL_REMOVED; continue; }
        if (!(lv & 1u)) {
            if (c == GAE_BC_R) lv += 1; else if (c == GAE_BC_AN || c == GAE_BC_EN) lv += 2;
        } else if (c == GAE_BC_L || c == GAE_BC_EN || c == GAE_BC_AN) lv += 1;
        lvl[i] = lv;
    }
    return GAE_OK;
}

void gae_bidi_line_l1(gae_engine_t *e, size_t start, size_t end){
    const uint8_t *oc = e->ocls; uint8_t *lvl = e->lvl; const uint8_t pl = e->para_level;
    int trailing = 1;                     /* scanning backwards from end of line */
    for (size_t i = end; i-- > start;) {
        uint8_t c = oc[i];
        if (c == GAE_BC_S || c == GAE_BC_B) { lvl[i] = pl; trailing = 1; continue; }
        if (c == GAE_BC_WS || is_iso_init(c) || c == GAE_BC_PDI) { if (trailing) lvl[i] = pl; continue; }
        if (is_removed(c)) continue;      /* X9-removed chars are transparent here */
        trailing = 0;
    }
}

size_t gae_bidi_line_order(const gae_engine_t *e, size_t start, size_t end, uint16_t *order){
    size_t m = 0; uint8_t maxl = 0, minodd = 0xFF;
    for (size_t i = start; i < end; i++) {
        uint8_t l = e->lvl[i];
        if (l == LVL_REMOVED) continue;
        order[m++] = (uint16_t)i;
        if (l > maxl) maxl = l;
        if ((l & 1u) && l < minodd) minodd = l;
    }
    if (minodd == 0xFF) return m;
    for (int L = maxl; L >= minodd; L--) {
        size_t k = 0;
        while (k < m) {
            if (e->lvl[order[k]] >= L) {
                size_t j = k; while (j < m && e->lvl[order[j]] >= L) j++;
                for (size_t a = k, b = j - 1; a < b; a++, b--) { uint16_t t = order[a]; order[a] = order[b]; order[b] = t; }
                k = j;
            } else k++;
        }
    }
    return m;
}

int gae_bidi_paragraph(gae_engine_t *e, gae_dir_t base){
    if (!e) return GAE_E_ARG;
    for (size_t i = 0; i < e->n; i++) e->ocls[i] = gae_ucd_bidi_class(e->cp[i]);
    if (base == GAE_DIR_AUTO_MAJORITY)   /* HL1 tailoring: majority of strong characters */
        base = gae_detect_dir(e->cp, e->n, 1);
    return gae_bidi_resolve(e, e->n, base == GAE_DIR_AUTO ? -1 : (base == GAE_DIR_RTL ? 1 : 0), 1);
}
