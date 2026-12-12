/* Shared by the host golden generator and the target self-test. */
#ifndef GAE_GOLDEN_H
#define GAE_GOLDEN_H
#include "gae_layout.h"
#include "gae_fonts.h"
#include <string.h>
static uint32_t gold_fnv(const uint8_t *p, size_t n){ uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
/* render one text at 24 px into an L4 576x288 surface, return FNV-1a of the pixels */
static uint32_t gold_render(gae_engine_t *e, uint8_t *fb, size_t fbsz, const char *t, uint32_t *lines){
    static const gae_bfont_t *const f[2] = {&gae_font_ar_24, &gae_font_lat_24};
    gae_fontset_t fs; gae_surface_t s; gae_layout_opts_t o;
    gae_fontset_init(&fs, f, 2);
    gae_surface_init(&s, fb, fbsz, GAE_PX_L4, 576, 288); gae_surface_clear(&s, 0);
    memset(&o, 0, sizeof o); o.base = GAE_DIR_AUTO_MAJORITY; o.uniform = 1; o.width = 560;
    gae_text_box(e, &fs, t, strlen(t), &o, &s, 8, 4, 280, 0, 15, lines);
    return gold_fnv(fb, 576 * 288 / 2);
}
#endif
