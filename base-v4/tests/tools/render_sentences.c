/* Renders text lines with the v4 engine into a PGM image (real engine output). */
#include "gae_layout.h"
#include "../../fonts/gae_fonts.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t arena[GAE_ENGINE_BYTES(1024)];
int main(int argc, char **argv){
    static uint8_t fb[576 * 2000];
    gae_engine_t e; gae_fontset_t fs; gae_surface_t s; gae_layout_opts_t o;
    int px = argc > 2 ? atoi(argv[2]) : 24, W = 576, H = argc > 3 ? atoi(argv[3]) : 288;
    const gae_bfont_t *f16[2] = {&gae_font_ar_16, &gae_font_lat_16}, *f20[2] = {&gae_font_ar_20, &gae_font_lat_20},
        *f24[2] = {&gae_font_ar_24, &gae_font_lat_24}, *f32[2] = {&gae_font_ar_32, &gae_font_lat_32};
    static char text[65536]; size_t len; FILE *in; uint32_t nl; long th;
    if (argc < 2) return 2;
    in = fopen(argv[1], "rb"); if (!in) return 2;
    len = fread(text, 1, sizeof text, in); fclose(in);
    gae_engine_init(&e, arena, sizeof arena);
    gae_fontset_init(&fs, px == 16 ? f16 : px == 20 ? f20 : px == 32 ? f32 : f24, 2);
    gae_surface_init(&s, fb, sizeof fb, GAE_PX_L8, (uint16_t)W, (uint16_t)H);
    gae_surface_clear(&s, 0);
    o.base = argc > 4 ? (gae_dir_t)atoi(argv[4]) : GAE_DIR_AUTO_MAJORITY; o.align = GAE_ALIGN_START; o.digits = GAE_DIGITS_KEEP; o.shape_flags = 0; o.uniform = 1; o.width = (uint16_t)(W - 16);
    th = gae_text_box(&e, &fs, text, len, &o, &s, 8, 4, H - 8, 0, 15, &nl);
    fprintf(stderr, "lines %u height %ld clipped %u\n", nl, th, s.clipped);
    printf("P5\n%d %d\n255\n", W, H);
    fwrite(fb, 1, (size_t)W * H, stdout);
    return 0;
}
