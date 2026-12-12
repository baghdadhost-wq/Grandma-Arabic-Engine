/* Grandma Arabic Engine (GAE) - independent embedded Arabic text engine.
 * Public API. Clean-room implementation; C99; no dynamic allocation in the core
 * shaping/bidi path (caller provides buffers). */
#ifndef GAE_H
#define GAE_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

#define GAE_VERSION_MAJOR 4
#define GAE_VERSION_MINOR 0
#define GAE_VERSION_PATCH 0
#define GAE_VERSION_STR   "4.0.0"

/* Max code points the convenience wrappers handle in one call.
 * Override at build time for tighter RAM. The low-level API
 * (gae_shape_logical/gae_bidi_*) uses caller buffers and has no such limit. */
#ifndef GAE_MAX_CPS
#define GAE_MAX_CPS 512
#endif

typedef enum { GAE_OK=0, GAE_E_BUFFER=-1, GAE_E_UTF8=-2, GAE_E_ARG=-3, GAE_E_RANGE=-4 } gae_status_t;
typedef enum { GAE_DIR_LTR=0, GAE_DIR_RTL=1, GAE_DIR_AUTO=2 } gae_dir_t;

/* UTF-8 <-> UTF-32 */
int gae_utf8_decode(const char *in, size_t in_len, uint32_t *out, size_t out_cap, size_t *out_len);
int gae_utf32_encode(const uint32_t *in, size_t in_len, char *out, size_t out_cap, size_t *out_len);

/* Core: logical UTF-32 -> visual-order UTF-32 (Arabic shaped to presentation
 * forms, bidi-reordered). base_dir GAE_DIR_AUTO picks from first strong char.
 * Returns number of output code points via *out_len. */
int gae_shape_bidi(const uint32_t *logical, size_t n, gae_dir_t base_dir,
                   uint32_t *visual, size_t cap, size_t *out_len);

/* Convenience: UTF-8 logical -> UTF-8 visual order. */
int gae_process_utf8(const char *in, size_t in_len, gae_dir_t base_dir,
                     char *out, size_t out_cap, size_t *out_len);

/* Word wrap a logical UTF-32 string into lines no wider than max_cols columns
 * (1 col per code point, a pragmatic monospace model). Fills line_starts[] with
 * start indices into the logical array; returns line count. */
int gae_wrap(const uint32_t *logical, size_t n, size_t max_cols,
             size_t *line_starts, size_t cap);

/* Introspection used by tests/tools. */
int      gae_is_arabic(uint32_t cp);
int      gae_is_transparent(uint32_t cp);   /* harakat / combining marks */
uint32_t gae_shape_form(uint32_t base, int joined_prev, int joined_next); /* -> presentation form */

const char *gae_version(void);

/* ===================== v4.0 additions (additive; v1..v3 API unchanged) ===================== */

/* Arabic-Indic digit mapping. Apply to LOGICAL text (digits are not shaped).
 * out may alias in (processed left-to-right in place). */
typedef enum {
    GAE_DIGITS_KEEP=0,              /* leave digits unchanged */
    GAE_DIGITS_ARABIC_INDIC=1,      /* '0'..'9' -> U+0660..U+0669  (٠..٩) */
    GAE_DIGITS_EXT_ARABIC_INDIC=2,  /* '0'..'9' -> U+06F0..U+06F9  (Persian/Urdu) */
    GAE_DIGITS_WESTERN=3            /* U+0660..9 / U+06F0..9 -> '0'..'9' */
} gae_digit_mode_t;
int gae_map_digits(const uint32_t *in, size_t n, gae_digit_mode_t mode,
                   uint32_t *out, size_t cap, size_t *out_len);

/* Options for the high-level pipeline (dynamic text / language switching). */
typedef struct {
    gae_dir_t        base_dir;   /* default GAE_DIR_AUTO */
    gae_digit_mode_t digits;     /* default GAE_DIGITS_KEEP */
} gae_opts_t;

#ifdef __cplusplus
}
#endif
#endif
