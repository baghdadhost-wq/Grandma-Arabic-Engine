/* bench_v3v4 - same program linked once against v3.0.0 and once against v4.0
 * (both built for Cortex-M55 -Os, same linker script and memory caps).
 * Calls the API common to both, gae_process_utf8(), on the 14 required
 * sentences and reports executed instructions (QEMU -icount, NOT cycles),
 * stack high-water above the idle baseline and the visual-order output hash.
 * v3 and v4 outputs are expected to differ where v3's bidi was incomplete. */
#include "gae.h"
#include "sentences.h"
#include <stdio.h>
#include <string.h>
extern volatile uint32_t g_systick_wraps;
uint32_t gae_stack_high_water(void); void gae_stack_repaint(void);
#define SYST_CSR (*(volatile uint32_t *)0xE000E010u)
#define SYST_RVR (*(volatile uint32_t *)0xE000E014u)
#define SYST_CVR (*(volatile uint32_t *)0xE000E018u)
static uint64_t ticks(void){
    uint32_t w, v;
    do { w = g_systick_wraps; v = SYST_CVR; } while (w != g_systick_wraps);
    return (uint64_t)w * 0x1000000u + (0xFFFFFFu - v);
}
static uint32_t fnv(const char *s, size_t n){ uint32_t h = 2166136261u; while (n--) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }
static char out[1024];
int main(void){
    double tpi; uint64_t t0, t1, sum = 0; uint32_t base, maxs = 0; uint32_t n = 2000000u;
    SYST_RVR = 0xFFFFFFu; SYST_CVR = 0; g_systick_wraps = 0; SYST_CSR = 7u;
    t0 = ticks(); __asm__ volatile("1: subs %0, %0, #1\n bne 1b" : "+r"(n) :: "cc"); t1 = ticks();
    tpi = (double)(t1 - t0) / 4000000.0;
    printf("bench_v3v4 lib=%s\n", BENCH_LIB);
    gae_stack_repaint(); base = gae_stack_high_water();
    for (size_t k = 0; k < NSENT; k++) {
        size_t ol = 0; int r; uint32_t s;
        gae_stack_repaint();
        t0 = ticks();
        r = gae_process_utf8(SENT[k], strlen(SENT[k]), GAE_DIR_AUTO, out, sizeof out, &ol);
        t1 = ticks();
        s = gae_stack_high_water() - base; if (s > maxs) maxs = s;
        sum += (uint64_t)((double)(t1 - t0) / tpi + 0.5);
        printf("%2u r=%d insn=%7lu stack+%5lu hash=%08lx\n", (unsigned)(k + 1), r,
               (unsigned long)((double)(t1 - t0) / tpi + 0.5), (unsigned long)s, (unsigned long)fnv(out, ol));
    }
    printf("TOTAL insn=%lu max_stack_above_baseline=%lu\n", (unsigned long)sum, (unsigned long)maxs);
    return 0;
}
