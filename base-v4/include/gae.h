/* Grandma Arabic Engine (GAE) - independent embedded Arabic text engine.
 * Public API. Clean-room implementation; C99; no dynamic allocation anywhere (caller provides
 * buffers). v4.0: full UAX #9/#14/#29, pixel layout, embedded fonts. */
#ifndef GAE_H
#define GAE_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "gae_engine.h"   /* v4 core: status/direction enums are shared */

#define GAE_VERSION_MAJOR 4
#define GAE_VERSION_MINOR 0
#define GAE_VERSION_PATCH 0
#define GAE_VERSION_STR   "4.0.0"

/* Max code points the _ctx convenience wrappers handle in one call.
 * Override at build time for tighter RAM. The low-level API
 * (gae_shape_logical/gae_bidi_*) uses caller buffers and has no such limit. */
#ifndef GAE_MAX_CPS
#define GAE_MAX_CPS 512
#endif

/* v3 compatibility layer (kept so existing integrations keep building).
 * New code should use gae_engine.h / gae_layout.h. The non-ctx wrappers below
 * run on a small stack engine of GAE_LEGACY_STACK_CPS code points (~4.5 KB
 * stack at 256); longer input returns GAE_E_RANGE -> use the _ctx variants. */
#ifndef GAE_LEGACY_STACK_CPS
#define GAE_LEGACY_STACK_CPS 256
#endif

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

/* DEPRECATED (v3): column-count wrapping. Use gae_layout_* (pixel widths).
 * Word wrap a logical UTF-32 string into lines no wider than max_cols columns
 * (1 col per code point, a pragmatic monospace model). Fills line_starts[] with
 * start indices into the logical array; returns line count. */
int gae_wrap(const uint32_t *logical, size_t n, size_t max_cols,
             size_t *line_starts, size_t cap);

/* Introspection used by tests/tools. */
int      gae_is_arabic(uint32_t cp);
int      gae_is_transparent(uint32_t cp);   /* harakat / combining marks */
uint32_t gae_shape_form(uint32_t base, int joined_prev, int joined_next); /* -> presentation form */

const char *gae_version(void);

#ifdef __cplusplus
}
#endif
#endif
