/* Grandma Arabic Engine v4 - text boundaries.
 * UAX #14 (Unicode 15.1 line breaking, with the numeric tailoring of
 * Example 7 / LB25 that the official LineBreakTest.txt uses) and
 * UAX #29 (extended grapheme clusters and word boundaries).
 * brk[i] describes the boundary BEFORE index i; index 0 never carries a
 * break and the end of text is always a boundary (callers know n).
 * `scratch` must hold n bytes; no heap, no globals. */
#include "gae_unicode.h"

#define ABS 0x80u   /* position absorbed into the previous one (LB9 / WB4) */

/* ---------------------------------------------------------------- UAX #14 */
static uint8_t lb1(uint32_t cp){
    uint8_t c = gae_ucd_line_break(cp);
    switch (c) {
    case GAE_LB_AI: case GAE_LB_SG: case GAE_LB_XX: return GAE_LB_AL;
    case GAE_LB_SA: return (gae_ucd_lbx(cp) & GAE_LBX_MN_MC) ? GAE_LB_CM : GAE_LB_AL;
    case GAE_LB_CJ: return GAE_LB_NS;
    default: return c;
    }
}
static int is_hard(uint8_t c){ return c == GAE_LB_BK || c == GAE_LB_CR || c == GAE_LB_LF || c == GAE_LB_NL; }
static int ak_like(const uint32_t *cp, const uint8_t *sc, size_t i){
    uint8_t c = sc[i] & 0x7Fu;
    return c == GAE_LB_AK || c == GAE_LB_AS || cp[i] == 0x25CCu;
}
static long next_base(const uint8_t *sc, size_t n, size_t i){
    for (size_t k = i + 1; k < n; k++) if (!(sc[k] & ABS)) return (long)k;
    return -1;
}
static long prev_base(const uint8_t *sc, size_t i){
    while (i-- > 0) if (!(sc[i] & ABS)) return (long)i;
    return -1;
}

void gae_uax14_breaks(const uint32_t *cp, size_t n, uint8_t *brk, uint8_t *sc){
    size_t i;
    long p = -1;            /* previous non-absorbed index                 */
    long bs = -1;           /* last non-absorbed, non-SP index             */
    unsigned ri = 0;        /* RI run length ending at p                    */
    int num = 0;            /* p ends a NU (NU|SY|IS)* chain                */
    int num_close = 0;      /* p is CL/CP closing such a chain              */
    if (!n) return;
    /* LB1 + LB9 + LB10: effective classes, absorbed marks flagged */
    for (i = 0; i < n; i++) {
        uint8_t c = lb1(cp[i]);
        if (c == GAE_LB_CM || c == GAE_LB_ZWJ) {
            long q = prev_base(sc, i);
            uint8_t pc = (q >= 0) ? (sc[q] & 0x7Fu) : GAE_LB_BK;
            if (i > 0 && !is_hard(pc) && pc != GAE_LB_SP && pc != GAE_LB_ZW) { sc[i] = (uint8_t)(ABS | pc); continue; }
            c = GAE_LB_AL;                                   /* LB10 */
        }
        sc[i] = c;
    }
    for (i = 0; i < n; i++) {
        uint8_t raw_prev, a, b, f = 0;
        brk[i] &= (uint8_t)~(GAE_BRK_LINE | GAE_BRK_MANDATORY);
        if (i == 0) goto advance;                                   /* LB2 */
        raw_prev = lb1(cp[i - 1]);
        b = lb1(cp[i]);
        if (raw_prev == GAE_LB_BK) { f = GAE_BRK_LINE | GAE_BRK_MANDATORY; goto set; }          /* LB4 */
        if (raw_prev == GAE_LB_CR && b == GAE_LB_LF) goto set;                                  /* LB5 */
        if (raw_prev == GAE_LB_CR || raw_prev == GAE_LB_LF || raw_prev == GAE_LB_NL) { f = GAE_BRK_LINE | GAE_BRK_MANDATORY; goto set; }
        if (is_hard(b)) goto set;                                                               /* LB6 */
        if (b == GAE_LB_SP || b == GAE_LB_ZW) goto set;                                         /* LB7 */
        if (bs >= 0 && (sc[bs] & 0x7Fu) == GAE_LB_ZW) { f = GAE_BRK_LINE; goto set; }           /* LB8 */
        if (raw_prev == GAE_LB_ZWJ) goto set;                                                   /* LB8a */
        if (sc[i] & ABS) goto set;                                                              /* LB9 */
        a = (uint8_t)(sc[p] & 0x7Fu);
        b = sc[i];
        if (a == GAE_LB_WJ || b == GAE_LB_WJ) goto set;                                         /* LB11 */
        if (a == GAE_LB_GL) goto set;                                                           /* LB12 */
        if (b == GAE_LB_GL && a != GAE_LB_SP && a != GAE_LB_BA && a != GAE_LB_HY) goto set;      /* LB12a */
        if (b == GAE_LB_CL || b == GAE_LB_CP || b == GAE_LB_EX || b == GAE_LB_IS || b == GAE_LB_SY) goto set; /* LB13 */
        {
            uint8_t bc = (bs >= 0) ? (sc[bs] & 0x7Fu) : 0xFFu;
            if (bc == GAE_LB_OP) goto set;                                                      /* LB14 */
            if (bc == GAE_LB_QU && (gae_ucd_lbx(cp[bs]) & GAE_LBX_QU_PI)) {                     /* LB15a */
                long q = prev_base(sc, (size_t)bs);
                uint8_t qc = (q >= 0) ? (sc[q] & 0x7Fu) : 0xFFu;
                if (q < 0 || is_hard(qc) || qc == GAE_LB_OP || qc == GAE_LB_QU || qc == GAE_LB_GL ||
                    qc == GAE_LB_SP || qc == GAE_LB_ZW) goto set;
            }
            if (b == GAE_LB_QU && (gae_ucd_lbx(cp[i]) & GAE_LBX_QU_PF)) {                       /* LB15b */
                long q = next_base(sc, n, i);
                uint8_t qc = (q >= 0) ? (sc[q] & 0x7Fu) : 0xFFu;
                if (q < 0 || qc == GAE_LB_SP || qc == GAE_LB_GL || qc == GAE_LB_WJ || qc == GAE_LB_CL ||
                    qc == GAE_LB_QU || qc == GAE_LB_CP || qc == GAE_LB_EX || qc == GAE_LB_IS ||
                    qc == GAE_LB_SY || is_hard(qc) || qc == GAE_LB_ZW) goto set;
            }
            if (b == GAE_LB_NS && (bc == GAE_LB_CL || bc == GAE_LB_CP)) goto set;               /* LB16 */
            if (b == GAE_LB_B2 && bc == GAE_LB_B2) goto set;                                    /* LB17 */
        }
        if (a == GAE_LB_SP) { f = GAE_BRK_LINE; goto set; }                                     /* LB18 */
        if (a == GAE_LB_QU || b == GAE_LB_QU) goto set;                                         /* LB19 */
        if (a == GAE_LB_CB || b == GAE_LB_CB) { f = GAE_BRK_LINE; goto set; }                   /* LB20 */
        if (b == GAE_LB_BA || b == GAE_LB_HY || b == GAE_LB_NS || a == GAE_LB_BB) goto set;      /* LB21 */
        if ((a == GAE_LB_HY || a == GAE_LB_BA) && p > 0) {                                      /* LB21a */
            long q = prev_base(sc, (size_t)p);
            if (q >= 0 && (sc[q] & 0x7Fu) == GAE_LB_HL) goto set;
        }
        if (a == GAE_LB_SY && b == GAE_LB_HL) goto set;                                         /* LB21b */
        if (b == GAE_LB_IN) goto set;                                                           /* LB22 */
        if ((a == GAE_LB_AL || a == GAE_LB_HL) && b == GAE_LB_NU) goto set;                     /* LB23 */
        if (a == GAE_LB_NU && (b == GAE_LB_AL || b == GAE_LB_HL)) goto set;
        if (a == GAE_LB_PR && (b == GAE_LB_ID || b == GAE_LB_EB || b == GAE_LB_EM)) goto set;   /* LB23a */
        if ((a == GAE_LB_ID || a == GAE_LB_EB || a == GAE_LB_EM) && b == GAE_LB_PO) goto set;
        if ((a == GAE_LB_PR || a == GAE_LB_PO) && (b == GAE_LB_AL || b == GAE_LB_HL)) goto set; /* LB24 */
        if ((a == GAE_LB_AL || a == GAE_LB_HL) && (b == GAE_LB_PR || b == GAE_LB_PO)) goto set;
        /* LB25 (Example 7 tailoring) */
        if ((a == GAE_LB_PR || a == GAE_LB_PO) && b == GAE_LB_NU) goto set;
        if ((a == GAE_LB_PR || a == GAE_LB_PO) && (b == GAE_LB_OP || b == GAE_LB_HY)) {
            long q = next_base(sc, n, i);
            if (q >= 0 && (sc[q] & 0x7Fu) == GAE_LB_NU) goto set;
        }
        if ((a == GAE_LB_OP || a == GAE_LB_HY) && b == GAE_LB_NU) goto set;
        if (num && (b == GAE_LB_NU || b == GAE_LB_SY || b == GAE_LB_IS || b == GAE_LB_CL || b == GAE_LB_CP)) goto set;
        if ((num || num_close) && (b == GAE_LB_PO || b == GAE_LB_PR)) goto set;
        /* LB26 / LB27 Korean */
        if (a == GAE_LB_JL && (b == GAE_LB_JL || b == GAE_LB_JV || b == GAE_LB_H2 || b == GAE_LB_H3)) goto set;
        if ((a == GAE_LB_JV || a == GAE_LB_H2) && (b == GAE_LB_JV || b == GAE_LB_JT)) goto set;
        if ((a == GAE_LB_JT || a == GAE_LB_H3) && b == GAE_LB_JT) goto set;
        if ((a == GAE_LB_JL || a == GAE_LB_JV || a == GAE_LB_JT || a == GAE_LB_H2 || a == GAE_LB_H3) && b == GAE_LB_PO) goto set;
        if (a == GAE_LB_PR && (b == GAE_LB_JL || b == GAE_LB_JV || b == GAE_LB_JT || b == GAE_LB_H2 || b == GAE_LB_H3)) goto set;
        if ((a == GAE_LB_AL || a == GAE_LB_HL) && (b == GAE_LB_AL || b == GAE_LB_HL)) goto set; /* LB28 */
        /* LB28a Brahmic orthographic syllables */
        if (a == GAE_LB_AP && ak_like(cp, sc, i)) goto set;
        if (ak_like(cp, sc, (size_t)p) && (b == GAE_LB_VF || b == GAE_LB_VI)) goto set;
        if (a == GAE_LB_VI && (b == GAE_LB_AK || cp[i] == 0x25CCu)) {
            long q = prev_base(sc, (size_t)p);
            if (q >= 0 && ak_like(cp, sc, (size_t)q)) goto set;
        }
        if (ak_like(cp, sc, (size_t)p) && ak_like(cp, sc, i)) {
            long q = next_base(sc, n, i);
            if (q >= 0 && (sc[q] & 0x7Fu) == GAE_LB_VF) goto set;
        }
        if (a == GAE_LB_IS && (b == GAE_LB_AL || b == GAE_LB_HL)) goto set;                     /* LB29 */
        if ((a == GAE_LB_AL || a == GAE_LB_HL || a == GAE_LB_NU) && b == GAE_LB_OP &&           /* LB30 */
            !(gae_ucd_lbx(cp[i]) & GAE_LBX_EA_FWH)) goto set;
        if (a == GAE_LB_CP && !(gae_ucd_lbx(cp[p]) & GAE_LBX_EA_FWH) &&
            (b == GAE_LB_AL || b == GAE_LB_HL || b == GAE_LB_NU)) goto set;
        if (a == GAE_LB_RI && b == GAE_LB_RI && (ri & 1u)) goto set;                            /* LB30a */
        if (b == GAE_LB_EM && (a == GAE_LB_EB || (gae_ucd_lbx(cp[p]) & GAE_LBX_PICT_CN))) goto set; /* LB30b */
        f = GAE_BRK_LINE;                                                                       /* LB31 */
    set:
        brk[i] |= f;
    advance:
        if (!(sc[i] & ABS)) {
            uint8_t c = sc[i];
            int was_num = num;
            ri = (c == GAE_LB_RI) ? ri + 1 : 0;
            num_close = was_num && (c == GAE_LB_CL || c == GAE_LB_CP);
            num = (c == GAE_LB_NU) || (was_num && (c == GAE_LB_SY || c == GAE_LB_IS));
            p = (long)i;
            if (c != GAE_LB_SP) bs = (long)i;
        }
    }
}

/* ---------------------------------------------------------- UAX #29 graphemes */
void gae_uax29_graphemes(const uint32_t *cp, size_t n, uint8_t *brk){
    unsigned ri = 0; int incb = 0, ep = 0;
    uint8_t pv = 0, a;
    for (size_t i = 0; i < n; i++) {
        uint8_t v = gae_ucd_grapheme(cp[i]), b = (uint8_t)GAE_GCB(v);
        int keep;
        brk[i] &= (uint8_t)~GAE_BRK_GRAPHEME;
        if (i == 0) keep = 1;
        else {
            a = (uint8_t)GAE_GCB(pv);
            if (a == GAE_GCB_CR && b == GAE_GCB_LF) keep = 1;                                    /* GB3 */
            else if (a == GAE_GCB_Control || a == GAE_GCB_CR || a == GAE_GCB_LF) keep = 0;        /* GB4 */
            else if (b == GAE_GCB_Control || b == GAE_GCB_CR || b == GAE_GCB_LF) keep = 0;        /* GB5 */
            else if (a == GAE_GCB_L && (b == GAE_GCB_L || b == GAE_GCB_V || b == GAE_GCB_LV || b == GAE_GCB_LVT)) keep = 1;
            else if ((a == GAE_GCB_LV || a == GAE_GCB_V) && (b == GAE_GCB_V || b == GAE_GCB_T)) keep = 1;
            else if ((a == GAE_GCB_LVT || a == GAE_GCB_T) && b == GAE_GCB_T) keep = 1;            /* GB6-8 */
            else if (b == GAE_GCB_Extend || b == GAE_GCB_ZWJ) keep = 1;                          /* GB9 */
            else if (b == GAE_GCB_SpacingMark) keep = 1;                                         /* GB9a */
            else if (a == GAE_GCB_Prepend) keep = 1;                                             /* GB9b */
            else if (incb == 2 && GAE_INCB(v) == GAE_INCB_Consonant) keep = 1;                   /* GB9c */
            else if (ep == 2 && GAE_PICT(v)) keep = 1;                                           /* GB11 */
            else if (a == GAE_GCB_RI && b == GAE_GCB_RI && (ri & 1u)) keep = 1;                  /* GB12/13 */
            else keep = 0;                                                                       /* GB999 */
        }
        if (!keep || i == 0) brk[i] |= (i == 0) ? 0 : GAE_BRK_GRAPHEME;
        /* state for the next boundary */
        {
            unsigned ic = GAE_INCB(v);
            if (ic == GAE_INCB_Consonant) incb = 1;
            else if (ic == GAE_INCB_Linker && incb) incb = 2;
            else if (ic == GAE_INCB_Extend && incb) {}
            else incb = 0;
        }
        if (GAE_PICT(v)) ep = 1;
        else if (b == GAE_GCB_Extend && ep == 1) ep = 1;
        else if (b == GAE_GCB_ZWJ && ep == 1) ep = 2;
        else ep = 0;
        ri = (b == GAE_GCB_RI) ? ri + 1 : 0;
        pv = v;
    }
}

/* ------------------------------------------------------------- UAX #29 words */
static int ahl(uint8_t c){ return c == GAE_WB_ALetter || c == GAE_WB_HL; }
static int midlq(uint8_t c){ return c == GAE_WB_MidLetter || c == GAE_WB_MidNumLet || c == GAE_WB_SQ; }
static int midnq(uint8_t c){ return c == GAE_WB_MidNum || c == GAE_WB_MidNumLet || c == GAE_WB_SQ; }
static int ign(uint8_t c){ return c == GAE_WB_Extend || c == GAE_WB_Format || c == GAE_WB_ZWJ; }
static int nl3(uint8_t c){ return c == GAE_WB_Newline || c == GAE_WB_CR || c == GAE_WB_LF; }

void gae_uax29_words(const uint32_t *cp, size_t n, uint8_t *brk, uint8_t *sc){
    size_t i;
    long p = -1; unsigned ri = 0;
    for (i = 0; i < n; i++) {
        uint8_t c = gae_ucd_word_break(cp[i]);
        if (i > 0 && ign(c)) {
            long q = prev_base(sc, i);
            uint8_t pc = (q >= 0) ? (sc[q] & 0x7Fu) : GAE_WB_Newline;
            if (!nl3(pc)) { sc[i] = (uint8_t)(ABS | c); continue; }
        }
        sc[i] = c;
    }
    for (i = 0; i < n; i++) {
        uint8_t a, b, rawp, rawb; int keep;
        brk[i] &= (uint8_t)~GAE_BRK_WORD;
        if (i == 0) goto adv;
        rawp = gae_ucd_word_break(cp[i - 1]); rawb = gae_ucd_word_break(cp[i]);
        if (rawp == GAE_WB_CR && rawb == GAE_WB_LF) keep = 1;                                    /* WB3 */
        else if (nl3(rawp) || nl3(rawb)) keep = 0;                                               /* WB3a/b */
        else if (rawp == GAE_WB_ZWJ && GAE_PICT(gae_ucd_grapheme(cp[i]))) keep = 1;               /* WB3c */
        else if (rawp == GAE_WB_WSegSpace && rawb == GAE_WB_WSegSpace) keep = 1;                 /* WB3d */
        else if (sc[i] & ABS) keep = 1;                                                          /* WB4 */
        else {
            long q2 = prev_base(sc, (size_t)p), nx = next_base(sc, n, i);
            uint8_t pp = (q2 >= 0) ? (sc[q2] & 0x7Fu) : 0xFFu, nn = (nx >= 0) ? (sc[nx] & 0x7Fu) : 0xFFu;
            a = (uint8_t)(sc[p] & 0x7Fu); b = sc[i];
            if (ahl(a) && ahl(b)) keep = 1;                                                      /* WB5 */
            else if (ahl(a) && midlq(b) && ahl(nn)) keep = 1;                                    /* WB6 */
            else if (ahl(pp) && midlq(a) && ahl(b)) keep = 1;                                    /* WB7 */
            else if (a == GAE_WB_HL && b == GAE_WB_SQ) keep = 1;                                 /* WB7a */
            else if (a == GAE_WB_HL && b == GAE_WB_DQ && nn == GAE_WB_HL) keep = 1;              /* WB7b */
            else if (pp == GAE_WB_HL && a == GAE_WB_DQ && b == GAE_WB_HL) keep = 1;              /* WB7c */
            else if (a == GAE_WB_Numeric && b == GAE_WB_Numeric) keep = 1;                       /* WB8 */
            else if (ahl(a) && b == GAE_WB_Numeric) keep = 1;                                    /* WB9 */
            else if (a == GAE_WB_Numeric && ahl(b)) keep = 1;                                    /* WB10 */
            else if (pp == GAE_WB_Numeric && midnq(a) && b == GAE_WB_Numeric) keep = 1;          /* WB11 */
            else if (a == GAE_WB_Numeric && midnq(b) && nn == GAE_WB_Numeric) keep = 1;          /* WB12 */
            else if (a == GAE_WB_Katakana && b == GAE_WB_Katakana) keep = 1;                     /* WB13 */
            else if ((ahl(a) || a == GAE_WB_Numeric || a == GAE_WB_Katakana || a == GAE_WB_ExtendNumLet) &&
                     b == GAE_WB_ExtendNumLet) keep = 1;                                         /* WB13a */
            else if (a == GAE_WB_ExtendNumLet && (ahl(b) || b == GAE_WB_Numeric || b == GAE_WB_Katakana)) keep = 1;
            else if (a == GAE_WB_RI && b == GAE_WB_RI && (ri & 1u)) keep = 1;                    /* WB15/16 */
            else keep = 0;
        }
        if (!keep) brk[i] |= GAE_BRK_WORD;
    adv:
        if (!(sc[i] & ABS)) { ri = ((sc[i] & 0x7Fu) == GAE_WB_RI) ? ri + 1 : 0; p = (long)i; }
    }
}

int gae_breaks(gae_engine_t *e){
    if (!e) return GAE_E_ARG;
    if (!e->n) return GAE_OK;
    for (size_t i = 0; i < e->n; i++) e->brk[i] = 0;
    /* e->cls is free scratch here (bidi stores its results in lvl). */
    gae_uax14_breaks(e->cp, e->n, e->brk, e->cls);
    gae_uax29_graphemes(e->cp, e->n, e->brk);
    gae_uax29_words(e->cp, e->n, e->brk, e->cls);
    return GAE_OK;
}
