/* Grandma Arabic Engine v4 - core engine API (C99, freestanding, no heap,
 * no mutable globals). Everything the engine needs at run time lives in a
 * caller-owned gae_engine_t whose scratch arena the caller supplies, so one
 * engine per task/thread is all that is needed for safe concurrent use.
 *
 * Pipeline for each paragraph (UAX #9 P1):
 *   UTF-8 -> code points -> Arabic joining (ArabicShaping.txt, lam-alef)
 *   -> UAX #9 levels (full algorithm, isolates, brackets)
 *   -> UAX #14 break opportunities + UAX #29 grapheme boundaries
 *   -> pixel-width line fitting with real font advances
 *   -> per-line L1 + L2 reordering + L4 mirroring -> positioned glyphs.
 */
#ifndef GAE_ENGINE_H
#define GAE_ENGINE_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

#define GAE4_VERSION_MAJOR 4
#define GAE4_VERSION_MINOR 0
#define GAE4_VERSION_PATCH 0
#define GAE4_VERSION_STR   "4.0.0"

/* status codes (v3-compatible values, new ones appended) */
#ifndef GAE_STATUS_DEFINED
#define GAE_STATUS_DEFINED
typedef enum { GAE_OK=0, GAE_E_BUFFER=-1, GAE_E_UTF8=-2, GAE_E_ARG=-3, GAE_E_RANGE=-4,
               GAE_E_STATE=-5, GAE_E_FONT=-6 } gae_status_t;
typedef enum { GAE_DIR_LTR=0, GAE_DIR_RTL=1, GAE_DIR_AUTO=2 } gae_dir_t;
#endif
/* Higher-level protocol (UAX #9 HL1): paragraph is RTL when it has at least as many
 * strong R/AL as strong L characters. Useful for Arabic notifications that start
 * with a Latin brand name ("WhatsApp ..."). Plain GAE_DIR_AUTO is UAX #9 P2/P3. */
#ifndef GAE_DIR_AUTO_MAJORITY
#define GAE_DIR_AUTO_MAJORITY ((gae_dir_t)3)
#endif

/* ------------------------------------------------------------------ UTF-8 */
/* Strict decoder: rejects overlong forms, surrogates (D800-DFFF), > U+10FFFF,
 * truncated sequences. Returns GAE_OK / GAE_E_UTF8 / GAE_E_BUFFER. On error
 * *out_len holds the number of code points decoded before the error and
 * *err_off (if non-NULL) the byte offset of the bad sequence. */
int gae_utf8_decode_strict(const char *in, size_t in_len, uint32_t *out, size_t cap,
                           size_t *out_len, size_t *err_off);
/* Lossy decoder for untrusted input (notifications): each maximal invalid
 * subpart becomes U+FFFD (Unicode "best practice"), never fails on bad bytes. */
int gae_utf8_decode_lossy(const char *in, size_t in_len, uint32_t *out, size_t cap,
                          size_t *out_len);
/* Encode one code point; returns bytes written (1..4) or 0 if it does not fit
 * or cp is invalid. */
size_t gae_utf8_put(uint32_t cp, char *out, size_t cap);
/* Decode one code point: returns bytes used (>0), 0 at end, or -k when the next
 * k bytes are a maximal invalid subpart (caller may substitute U+FFFD). */
int gae_utf8_next(const char *in, size_t n, uint32_t *cp);

/* --------------------------------------------------- Unicode properties */
typedef enum { GAE_BC_L, GAE_BC_R, GAE_BC_AL, GAE_BC_EN, GAE_BC_ES, GAE_BC_ET, GAE_BC_AN,
  GAE_BC_CS, GAE_BC_NSM, GAE_BC_BN, GAE_BC_B, GAE_BC_S, GAE_BC_WS, GAE_BC_ON, GAE_BC_LRE,
  GAE_BC_LRO, GAE_BC_RLE, GAE_BC_RLO, GAE_BC_PDF, GAE_BC_LRI, GAE_BC_RLI, GAE_BC_FSI,
  GAE_BC_PDI, GAE_BC_COUNT } gae_bidi_class_t;
typedef enum { GAE_JT_U, GAE_JT_R, GAE_JT_L, GAE_JT_D, GAE_JT_C, GAE_JT_T } gae_joining_t;
uint8_t  gae_ucd_bidi_class(uint32_t cp);
uint8_t  gae_ucd_joining_type(uint32_t cp);
uint8_t  gae_ucd_line_break(uint32_t cp);      /* GAE_LB_* (see gae_unicode.h) */
uint8_t  gae_ucd_grapheme(uint32_t cp);        /* low 4 bits GCB, bits4-5 InCB, bit6 ExtPict */
uint8_t  gae_ucd_word_break(uint32_t cp);
uint32_t gae_ucd_mirror(uint32_t cp);          /* Bidi_Mirroring_Glyph or cp */
const char *gae_ucd_version(void);

/* ------------------------------------------------------------- engine */
/* Bytes of arena needed per code point of paragraph capacity. */
#define GAE_ENGINE_BYTES_PER_CP 14u
/* Fixed part of the arena (bracket list + isolate stack). */
#define GAE_ENGINE_FIXED_BYTES 896u
#define GAE_ENGINE_BYTES(max_cps) (GAE_ENGINE_FIXED_BYTES + (size_t)(max_cps)*GAE_ENGINE_BYTES_PER_CP + 8u)

typedef struct gae_engine {
    /* arrays carved out of the caller's arena (all of length cap) */
    uint32_t *cp;     /* logical code points of the current paragraph          */
    uint16_t *form;   /* shaped presentation form (0 = cp itself, 0xFFFF = consumed by ligature) */
    uint8_t  *ocls;   /* original bidi class                                    */
    uint8_t  *cls;    /* working bidi class                                     */
    uint8_t  *lvl;    /* resolved embedding level (0xFF = removed by X9)        */
    uint8_t  *brk;    /* GAE_BRK_* flags (break opportunity before index i)     */
    uint16_t *idx;    /* scratch: isolating run sequence / per-glyph x position */
    uint16_t *aux;    /* scratch: bracket match / visual order map              */
    uint16_t *bstack; /* BD16 bracket stack (2 x 63)                            */
    uint16_t *dstack; /* X1-X8 directional status stack (127 entries)           */
    size_t   cap;     /* paragraph capacity in code points                      */
    size_t   n;       /* code points in the current paragraph                   */
    uint8_t  para_level;
    uint8_t  flags;
    uint16_t chunked; /* number of over-long paragraphs that had to be split    */
} gae_engine_t;

/* Initialise an engine on a caller arena. Returns GAE_OK, or GAE_E_ARG if the
 * arena is too small for at least 16 code points. Capacity = derived from size. */
int    gae_engine_init(gae_engine_t *e, void *arena, size_t arena_bytes);
size_t gae_engine_capacity(const gae_engine_t *e);

/* break flags stored in e->brk[i] (describe the boundary BEFORE index i) */
#define GAE_BRK_LINE      0x01u  /* UAX #14 break opportunity        */
#define GAE_BRK_MANDATORY 0x02u  /* UAX #14 mandatory break          */
#define GAE_BRK_GRAPHEME  0x04u  /* UAX #29 grapheme cluster boundary */
#define GAE_BRK_WORD      0x08u  /* UAX #29 word boundary            */

/* Load one paragraph of code points into the engine (copied). */
int gae_engine_load(gae_engine_t *e, const uint32_t *cps, size_t n);
/* Arabic joining + lam-alef ligature into e->form[]. flags: GAE_SHAPE_* */
#define GAE_FORM_CONSUMED 0xFFFFu  /* e->form value: drawn by a ligature elsewhere */
#define GAE_SHAPE_LIG_ALLAH 0x01u    /* use U+FDF2 for the isolated word "الله" */
#define GAE_SHAPE_NO_LAMALEF 0x02u
int gae_shape(gae_engine_t *e, unsigned flags);
/* UAX #9 P2-I2 for the loaded paragraph. base: LTR/RTL/AUTO. */
int gae_bidi_paragraph(gae_engine_t *e, gae_dir_t base);
/* UAX #9 L1 for the line [start,end) using original classes (modifies lvl). */
void gae_bidi_line_l1(gae_engine_t *e, size_t start, size_t end);
/* UAX #9 L2: write visual order of logical indices [start,end) into order[]
 * (removed X9 characters are skipped). Returns count written. */
size_t gae_bidi_line_order(const gae_engine_t *e, size_t start, size_t end, uint16_t *order);
/* UAX #14 + UAX #29 boundaries into e->brk[] for the loaded paragraph. */
int gae_breaks(gae_engine_t *e);

/* Glyph code point to draw for logical index i at its resolved level:
 * shaped form, L4 mirroring, optional digit substitution. 0 = draws nothing. */
#define GAE_DIGITS_KEEP        0
#define GAE_DIGITS_ARABIC_INDIC 1   /* 0-9 -> U+0660..0669           */
#define GAE_DIGITS_PERSIAN     2   /* 0-9 -> U+06F0..06F9           */
#define GAE_DIGITS_WESTERN     3   /* U+0660..0669/06F0..06F9 -> 0-9 */
uint32_t gae_glyph_for(const gae_engine_t *e, size_t i, int digits);
/* Paragraph direction from content: majority=0 -> UAX #9 P2 first strong (L if none),
 * majority=1 -> HL1 majority of strong characters (ties -> RTL). */
gae_dir_t gae_detect_dir(const uint32_t *cp, size_t n, int majority);
/* 1 if cp occupies no horizontal space (marks, joiners, bidi controls, BN). */
int gae_is_zero_width(uint32_t cp);
int gae_is_mark(uint32_t cp);      /* Joining_Type T and gc Mn/Me (combining) */

/* Emit the glyph code points of line [s,end) of the loaded paragraph in visual
 * (left-to-right) order, each combining mark right after its base. Applies L1. */
int gae_engine_emit_line(gae_engine_t *e, size_t s, size_t end, int digits,
                         int (*put)(void *user, uint32_t glyph_cp), void *user);
/* One-shot UTF-8 logical -> UTF-8 visual (single line per paragraph, no wrap).
 * Paragraph separators are preserved in place. Uses only the engine arena. */
int gae_engine_visual_utf8(gae_engine_t *e, const char *in, size_t in_len, gae_dir_t base,
                           unsigned shape_flags, int digits, char *out, size_t out_cap,
                           size_t *out_len);

#ifdef __cplusplus
}
#endif
#endif
