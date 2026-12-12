/* Unicode property lookups over generated run tables (binary search). */
#include "gae_unicode.h"
#include "gae_ucd_data.h"

static uint8_t run_lookup(const uint32_t *t, size_t n, uint32_t cp){
    size_t lo = 0, hi = n;            /* find last entry with start <= cp */
    if (cp > 0x10FFFFu) cp = 0x10FFFFu;
    while (hi - lo > 1) {
        size_t mid = lo + (hi - lo) / 2;
        if ((t[mid] >> 8) <= cp) lo = mid; else hi = mid;
    }
    return (uint8_t)(t[lo] & 0xFFu);
}
uint8_t gae_ucd_bidi_class(uint32_t cp){
    if (cp < 0x80u) {                  /* fast path for ASCII */
        if (cp >= 'a' && cp <= 'z') return GAE_BC_L;
        if (cp >= 'A' && cp <= 'Z') return GAE_BC_L;
        if (cp >= '0' && cp <= '9') return GAE_BC_EN;
    }
    return run_lookup(T_gae_ucd_bc, GAE_UCD_BC_N, cp);
}
uint8_t gae_ucd_joining_type(uint32_t cp){ return run_lookup(T_gae_ucd_jt, GAE_UCD_JT_N, cp); }
uint8_t gae_ucd_line_break(uint32_t cp){ return run_lookup(T_gae_ucd_lb, GAE_UCD_LB_N, cp); }
uint8_t gae_ucd_lbx(uint32_t cp){ return run_lookup(T_gae_ucd_lbx, GAE_UCD_LBX_N, cp); }
uint8_t gae_ucd_grapheme(uint32_t cp){ return run_lookup(T_gae_ucd_gcb, GAE_UCD_GCB_N, cp); }
uint8_t gae_ucd_word_break(uint32_t cp){ return run_lookup(T_gae_ucd_wb, GAE_UCD_WB_N, cp); }
const char *gae_ucd_version(void){ return GAE_UCD_VERSION; }

uint32_t gae_ucd_mirror(uint32_t cp){
    size_t lo = 0, hi = GAE_UCD_MIRROR_N;
    if (cp > 0xFFFFu) return cp;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        uint32_t c = T_gae_ucd_mirror[mid][0];
        if (c == cp) return T_gae_ucd_mirror[mid][1];
        if (c < cp) lo = mid + 1; else hi = mid;
    }
    return cp;
}
int gae_ucd_bracket(uint32_t cp, uint32_t *pair){
    size_t lo = 0, hi = GAE_UCD_BRACKET_N;
    if (cp > 0xFFFFu) return 0;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        uint32_t c = T_gae_ucd_bracket[mid][0];
        if (c == cp) { if (pair) *pair = T_gae_ucd_bracket[mid][1]; return T_gae_ucd_bracket[mid][2]; }
        if (c < cp) lo = mid + 1; else hi = mid;
    }
    return 0;
}
uint16_t gae_ucd_form(uint32_t base, int pos){
    size_t lo = 0, hi = GAE_UCD_FORMS_N;
    if (base > 0xFFFFu || pos < 0 || pos > 3) return 0;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        uint32_t c = T_gae_ucd_forms[mid][0];
        if (c == base) return T_gae_ucd_forms[mid][1 + pos];
        if (c < base) lo = mid + 1; else hi = mid;
    }
    return 0;
}
uint16_t gae_ucd_lamalef(uint32_t alef, int final_form){
    for (int i = 0; i < GAE_UCD_LAMALEF_N; i++)
        if (T_gae_ucd_lamalef[i][0] == alef) return T_gae_ucd_lamalef[i][final_form ? 2 : 1];
    return 0;
}
