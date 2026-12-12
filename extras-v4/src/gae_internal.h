#ifndef GAE_INTERNAL_H
#define GAE_INTERNAL_H
#include "gae.h"
#include "gae_arabic_tables.h"
/* bidi character classes (subset of UAX#9) */
typedef enum { BC_L, BC_R, BC_AL, BC_EN, BC_AN, BC_ES, BC_ET, BC_CS, BC_WS, BC_ON, BC_BN } gae_bc_t;
gae_bc_t gae_bidi_class(uint32_t cp);
const gae_letter_t *gae_lookup_letter(uint32_t cp);
int gae_lamalef_form(uint32_t alef, int final_form, uint32_t *out);
uint32_t gae_mirror(uint32_t cp);
/* shaping: logical utf32 -> shaped utf32 (presentation forms, lam-alef). */
int gae_shape_logical(const uint32_t *in, size_t n, uint32_t *out, size_t cap, size_t *outn);
/* bidi: assign levels for shaped[] of length n, base dir; fill levels[]. */
void gae_bidi_levels(const uint32_t *s, size_t n, gae_dir_t base, uint8_t *levels, int *base_level_out);
/* bidi L2: reorder indices in place for display given levels. */
void gae_bidi_reorder(const uint32_t *s, const uint8_t *levels, size_t n, uint32_t *out);
void gae_bidi_reorder_buf(const uint32_t *s, const uint8_t *levels, size_t n, uint32_t *out,
                          uint16_t *cs, uint16_t *cl, uint16_t *ci, uint8_t *cv);
#endif
