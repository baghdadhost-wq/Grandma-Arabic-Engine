/* Grandma Arabic Engine v4 - minimal software renderer (caller-owned surfaces).
 * Formats: L8 (1 byte/pixel), L4 (2 pixels/byte, high nibble = left pixel) and
 * L1 (8 pixels/byte, MSB = left). Pixels are intensities (0 = off). */
#ifndef GAE_RENDER_H
#define GAE_RENDER_H
#include <stdint.h>
#include <stddef.h>
#include "gae_bfont.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { GAE_PX_L8 = 0, GAE_PX_L4 = 1, GAE_PX_L1 = 2 } gae_pxfmt_t;

typedef struct {
    uint8_t *buf;
    uint16_t w, h, stride;        /* stride in bytes                           */
    uint8_t  fmt;                 /* gae_pxfmt_t                               */
    int16_t  cx0, cy0, cx1, cy1;  /* clip rectangle, inclusive-exclusive        */
    uint32_t clipped;             /* ink pixels dropped by clipping (diagnostic) */
} gae_surface_t;

size_t gae_surface_bytes(gae_pxfmt_t fmt, uint16_t w, uint16_t h);
int  gae_surface_init(gae_surface_t *s, void *buf, size_t bytes, gae_pxfmt_t fmt, uint16_t w, uint16_t h);
void gae_surface_clip(gae_surface_t *s, int x0, int y0, int x1, int y1);
void gae_surface_clear(gae_surface_t *s, uint8_t v15);
void gae_surface_fill(gae_surface_t *s, int x, int y, int w, int h, uint8_t v15);
void gae_surface_rect(gae_surface_t *s, int x, int y, int w, int h, uint8_t v15); /* outline */
uint8_t gae_surface_get(const gae_surface_t *s, int x, int y);                   /* 0..15 */
/* Alpha-blend a glyph (box top-left at x,y) with intensity ink (0..15). */
void gae_draw_glyph(gae_surface_t *s, const gae_bfont_t *f, const gae_glyph_t *g, int x, int y, uint8_t ink);
#ifdef __cplusplus
}
#endif
#endif
