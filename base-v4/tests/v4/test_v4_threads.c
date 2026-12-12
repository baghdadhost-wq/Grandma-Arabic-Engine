/* Concurrency: each thread owns its engine arena + fontset + surface. The v4
 * API keeps no mutable global state, so results must match the single-thread
 * reference exactly. Run under ThreadSanitizer as well (see TEST_RESULTS.md). */
#include "gae_layout.h"
#include "gae_fonts.h"
#include "tcheck.h"
#include "sentences.h"
#include <pthread.h>
#include <string.h>

#define NT 8
#define ITER 2000
static char REF[NSENT][1024];
static size_t REFN[NSENT];
static uint32_t REFSUM;
static int bad[NT];

static uint32_t render_sum(gae_engine_t *e){
    static const gae_bfont_t *const f[2] = {&gae_font_ar_16, &gae_font_lat_16};
    gae_fontset_t fs; gae_surface_t s; uint8_t fb[576 * 40]; gae_layout_opts_t o; uint32_t sum = 0, nl;
    gae_fontset_init(&fs, f, 2);
    memset(&o, 0, sizeof o); o.base = GAE_DIR_AUTO_MAJORITY; o.uniform = 1; o.width = 560;
    for (size_t i = 0; i < NSENT; i++) {
        gae_surface_init(&s, fb, sizeof fb, GAE_PX_L8, 576, 40); gae_surface_clear(&s, 0);
        gae_text_box(e, &fs, SENT[i], strlen(SENT[i]), &o, &s, 8, 2, 38, 0, 15, &nl);
        for (size_t k = 0; k < sizeof fb; k++) sum = sum * 31u + fb[k];
    }
    return sum;
}

static void *worker(void *arg){
    int id = (int)(size_t)arg;
    uint8_t arena[GAE_ENGINE_BYTES(256)];    /* on the thread's own stack */
    gae_engine_t e; char out[1024]; size_t ol;
    gae_engine_init(&e, arena, sizeof arena);
    for (int it = 0; it < ITER; it++) {
        size_t i = (size_t)(it + id) % NSENT;
        if (gae_engine_visual_utf8(&e, SENT[i], strlen(SENT[i]), GAE_DIR_AUTO_MAJORITY, 0, 0, out, sizeof out, &ol) != GAE_OK ||
            ol != REFN[i] || memcmp(out, REF[i], ol) != 0) bad[id]++;
        if (it % 200 == 0 && render_sum(&e) != REFSUM) bad[id]++;
    }
    return NULL;
}

int main(void){
    static uint8_t arena[GAE_ENGINE_BYTES(256)];
    gae_engine_t e; pthread_t th[NT]; int total = 0;
    gae_engine_init(&e, arena, sizeof arena);
    for (size_t i = 0; i < NSENT; i++)
        CK(gae_engine_visual_utf8(&e, SENT[i], strlen(SENT[i]), GAE_DIR_AUTO_MAJORITY, 0, 0, REF[i], sizeof REF[i], &REFN[i]) == GAE_OK, "reference");
    REFSUM = render_sum(&e);
    for (int t = 0; t < NT; t++) pthread_create(&th[t], NULL, worker, (void *)(size_t)t);
    for (int t = 0; t < NT; t++) { pthread_join(th[t], NULL); total += bad[t]; }
    printf("  %d threads x %d iterations (text + rendering): %d mismatches\n", NT, ITER, total);
    CK(total == 0, "no cross-thread interference");
    DONE("test_v4_threads");
}
