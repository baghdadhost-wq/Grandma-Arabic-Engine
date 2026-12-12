/* Internal Unicode property enums. Order MUST match tools/gen_ucd_tables.py. */
#ifndef GAE_UNICODE_H
#define GAE_UNICODE_H
#include "gae_engine.h"
enum { GAE_LB_XX, GAE_LB_BK, GAE_LB_CR, GAE_LB_LF, GAE_LB_CM, GAE_LB_NL, GAE_LB_SG, GAE_LB_WJ,
  GAE_LB_ZW, GAE_LB_GL, GAE_LB_SP, GAE_LB_ZWJ, GAE_LB_B2, GAE_LB_BA, GAE_LB_BB, GAE_LB_HY,
  GAE_LB_CB, GAE_LB_CL, GAE_LB_CP, GAE_LB_EX, GAE_LB_IN, GAE_LB_NS, GAE_LB_OP, GAE_LB_QU,
  GAE_LB_IS, GAE_LB_NU, GAE_LB_PO, GAE_LB_PR, GAE_LB_SY, GAE_LB_AI, GAE_LB_AK, GAE_LB_AL,
  GAE_LB_AP, GAE_LB_AS, GAE_LB_CJ, GAE_LB_EB, GAE_LB_EM, GAE_LB_H2, GAE_LB_H3, GAE_LB_HL,
  GAE_LB_ID, GAE_LB_JL, GAE_LB_JV, GAE_LB_JT, GAE_LB_RI, GAE_LB_SA, GAE_LB_VF, GAE_LB_VI,
  GAE_LB_COUNT };
/* extra line-break related flags (gae_ucd_lbx) */
#define GAE_LBX_QU_PI   1u
#define GAE_LBX_QU_PF   2u
#define GAE_LBX_EA_FWH  4u
#define GAE_LBX_PICT_CN 8u
#define GAE_LBX_MN_MC   16u
uint8_t gae_ucd_lbx(uint32_t cp);
enum { GAE_GCB_Other, GAE_GCB_CR, GAE_GCB_LF, GAE_GCB_Control, GAE_GCB_Extend, GAE_GCB_ZWJ,
  GAE_GCB_RI, GAE_GCB_Prepend, GAE_GCB_SpacingMark, GAE_GCB_L, GAE_GCB_V, GAE_GCB_T,
  GAE_GCB_LV, GAE_GCB_LVT };
enum { GAE_INCB_None, GAE_INCB_Linker, GAE_INCB_Consonant, GAE_INCB_Extend };
#define GAE_GCB(v)    ((v)&15u)
#define GAE_INCB(v)   (((v)>>4)&3u)
#define GAE_PICT(v)   (((v)>>6)&1u)
enum { GAE_WB_Other, GAE_WB_CR, GAE_WB_LF, GAE_WB_Newline, GAE_WB_Extend, GAE_WB_ZWJ, GAE_WB_RI,
  GAE_WB_Format, GAE_WB_Katakana, GAE_WB_HL, GAE_WB_ALetter, GAE_WB_SQ, GAE_WB_DQ,
  GAE_WB_MidNumLet, GAE_WB_MidLetter, GAE_WB_MidNum, GAE_WB_Numeric, GAE_WB_ExtendNumLet,
  GAE_WB_WSegSpace };
/* bracket lookup: returns 1=open,2=close,0=none; *pair receives the paired bracket */
int gae_ucd_bracket(uint32_t cp, uint32_t *pair);
/* Arabic forms: base -> form for position (0 iso,1 fin,2 ini,3 med); 0 if none */
uint16_t gae_ucd_form(uint32_t base, int pos);
uint16_t gae_ucd_lamalef(uint32_t alef, int final_form);
/* boundary algorithms on arrays of code points (used by gae_breaks and tests) */
void gae_uax14_breaks(const uint32_t *cp, size_t n, uint8_t *brk, uint8_t *scratch); /* LINE/MANDATORY; scratch n bytes */
void gae_uax29_graphemes(const uint32_t *cp, size_t n, uint8_t *brk); /* sets GRAPHEME */
void gae_uax29_words(const uint32_t *cp, size_t n, uint8_t *brk, uint8_t *scratch);  /* WORD; scratch n bytes */
/* bidi core on class arrays (used by gae_bidi_paragraph and the BidiTest runner) */
int gae_bidi_resolve(gae_engine_t *e, size_t n, int para_level /* 0,1 or -1 auto */, int use_brackets);
int gae_utf8_next(const char *in, size_t n, uint32_t *cp);
/* logical index of the base a combining mark at t belongs to, or -1 */
long gae_mark_base(const gae_engine_t *e, size_t t);
static inline int gae_cls_zero_width(uint8_t c){
    return c == GAE_BC_NSM || c == GAE_BC_BN || c == GAE_BC_B || (c >= GAE_BC_LRE && c <= GAE_BC_PDI);
}
#endif
