/* The "Minimal use" example of INTEGRATION_REQUIREMENTS.md, compiled and run so the
 * document cannot drift from the API. Prints the text height and line count. */
#include "grandma_arabic.h"
#include "gae_fonts.h"
#include <stdio.h>
#include <string.h>
static uint8_t arena[GAE_ENGINE_BYTES(1024)];
static uint8_t fb[576 * 288 / 2];                       /* 4-bit frame */
int main(void){
    gae_engine_t e; gae_fontset_t fs; gae_surface_t s;
    const gae_bfont_t *fonts[] = { &gae_font_ar_24, &gae_font_lat_24 };
    size_t ink = 0;
    if (gae_engine_init(&e, arena, sizeof arena) != GAE_OK) return 1;
    gae_fontset_init(&fs, fonts, 2);
    if (gae_surface_init(&s, fb, sizeof fb, GAE_PX_L4, 576, 288) != GAE_OK) return 1;
    gae_surface_clear(&s, 0);
    gae_layout_opts_t o = { GAE_DIR_AUTO_MAJORITY, GAE_ALIGN_START, GAE_DIGITS_KEEP, 0, 1, 560 };
    const char *t = "لديك 15 رسالة جديدة من WhatsApp";
    uint32_t lines;
    long h = gae_text_box(&e, &fs, t, strlen(t), &o, &s, 8, 8, 272, 0 /*scroll*/, 15 /*ink*/, &lines);
    for (size_t i = 0; i < sizeof fb; i++) ink += fb[i] != 0;
    printf("height %ld px, %u line(s), %zu non-empty bytes\n", h, (unsigned)lines, ink);
    return (h > 0 && lines == 1 && ink > 100) ? 0 : 1;
}
