/* grandma_arabic.h - stable convenience API with the names requested by the
 * project spec. Thin wrappers over the gae_* core (include/gae.h et al.).
 * Including this one header also gives the whole v4 API (gae_engine.h,
 * gae_bfont.h, gae_layout.h, gae_render.h, gae_i18n.h). */
#ifndef GRANDMA_ARABIC_H
#define GRANDMA_ARABIC_H
#include "gae.h"
#include "gae_lang.h"
#include "gae_font.h"
/* v4 API (caller-owned arena, no heap, no mutable globals) */
#include "gae_engine.h"
#include "gae_bfont.h"
#include "gae_layout.h"
#include "gae_render.h"
#include "gae_i18n.h"
#ifdef __cplusplus
extern "C" {
#endif
int         arabic_init(void);                 /* registers Arabic; keeps others */
int         arabic_detect(const char *utf8, size_t n); /* 1 if any Arabic cp */
int         arabic_shape(const char *in_utf8, size_t n, char *out_utf8, size_t cap, size_t *out_len);
int         arabic_bidi (const char *in_utf8, size_t n, gae_dir_t base, char *out_utf8, size_t cap, size_t *out_len);
int         arabic_measure(const char *visual_utf8, size_t n, int *width_px);
int         arabic_wrap(const char *utf8, size_t n, size_t max_cols, size_t *starts, size_t cap); /* ->lines */
int         arabic_render(const char *in_utf8, size_t n, char *visual_utf8, size_t cap, size_t *out_len); /* shape+bidi */
void        arabic_deinit(void);
const char *arabic_version(void);
#ifdef __cplusplus
}
#endif
#endif
