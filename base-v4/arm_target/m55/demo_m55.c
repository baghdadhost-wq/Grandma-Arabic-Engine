/* grandma_arabic_demo - Grandma Arabic Engine v4 on an emulated Cortex-M55.
 * Runs on QEMU mps3-an547 with memory capped to the G2 sizes (see link script).
 * 1) self-test: visual strings and 24 px L4 renders of 21 texts must be
 *    byte-identical to the host build (golden_data.h);
 * 2) measures executed instructions (QEMU -icount + SysTick, NOT cycles),
 *    stack high-water marks and heap use for each step.
 * Output goes to the host console through semihosting. */
#include "golden.h"
#include "sentences.h"
#include "golden_data.h"
#include "gae_i18n.h"
#include <stdio.h>
#include <string.h>
#ifdef GAE_UART_OUT
#define GAE_PLATFORM_STR "Renode 1.17.0, generic Cortex-M55 board arm_target/renode/g2_m55.repl"
#else
#define GAE_PLATFORM_STR "QEMU mps3-an547"
#endif

extern volatile uint32_t g_systick_wraps;
uint32_t gae_stack_high_water(void); void gae_stack_repaint(void); uint32_t gae_stack_size(void); uint32_t gae_heap_used(void);

#define SYST_CSR (*(volatile uint32_t *)0xE000E010u)
#define SYST_RVR (*(volatile uint32_t *)0xE000E014u)
#define SYST_CVR (*(volatile uint32_t *)0xE000E018u)
static void timer_start(void){ SYST_RVR = 0xFFFFFFu; SYST_CVR = 0; g_systick_wraps = 0; SYST_CSR = 7u; }
static uint64_t ticks(void){
    uint32_t w, v;
    do { w = g_systick_wraps; v = SYST_CVR; } while (w != g_systick_wraps);
    return (uint64_t)w * 0x1000000u + (0xFFFFFFu - v);
}
static double TPI = 1.0;        /* SysTick ticks per executed instruction (calibrated) */
static uint64_t insns(uint64_t t0, uint64_t t1){ return (uint64_t)((double)(t1 - t0) / TPI + 0.5); }

static void calibrate(void){
    uint64_t t0, t1; uint32_t n = 2000000u;
    t0 = ticks();
    __asm__ volatile("1: subs %0, %0, #1\n bne 1b" : "+r"(n) :: "cc");   /* 2 instructions per pass */
    t1 = ticks();
    TPI = (double)(t1 - t0) / 4000000.0;
}

static uint8_t arena[GAE_ENGINE_BYTES(1024)];
__attribute__((section(".sram"))) static uint8_t fb[576 * 288 / 2];     /* L4 frame: 82,944 B */
static char outbuf[2048];
static char longtxt[4200];

int main(void){
    gae_engine_t e; size_t ol; uint32_t nl; int fails = 0;
    uint64_t t0, t1, sum_v = 0, sum_r = 0; uint32_t st_v = 0, st_r = 0, base_sw;
    printf("grandma_arabic_demo (GAE %s, UCD %s) on emulated Cortex-M55 (%s)\n", GAE4_VERSION_STR, gae_ucd_version(), GAE_PLATFORM_STR);
    printf("memory capped to G2 model: ITCM 256K, DTCM 512K, SRAM 3M, MRAM 3.75M; stack %u B (MSPLIM)\n", (unsigned)gae_stack_size());
    timer_start(); calibrate();
    printf("SysTick ticks per executed instruction (calibration): %.4f\n", TPI);
    if (gae_engine_init(&e, arena, sizeof arena) != GAE_OK) { printf("engine init failed\n"); return 1; }
    printf("sizeof(gae_engine_t)=%u B, arena for 1024 cps=%u B, for 256 cps=%u B\n",
           (unsigned)sizeof(gae_engine_t), (unsigned)GAE_ENGINE_BYTES(1024), (unsigned)GAE_ENGINE_BYTES(256));

    gae_stack_repaint(); base_sw = gae_stack_high_water();
    printf("\n%-3s %-7s %-10s %-10s %-9s %s\n", "#", "result", "shape+bidi", "layout+L4", "lines", "text (instructions executed)");
    for (size_t k = 0; k < NSENT + NEXTRA; k++) {
        const char *t = k < NSENT ? SENT[k] : EXTRA[k - NSENT];
        uint32_t h, s1, s2; int ok;
        gae_stack_repaint();
        t0 = ticks();
        gae_engine_visual_utf8(&e, t, strlen(t), GAE_DIR_AUTO_MAJORITY, 0, 0, outbuf, sizeof outbuf, &ol);
        t1 = ticks(); s1 = gae_stack_high_water();
        if (k < NSENT) sum_v += insns(t0, t1);
        ok = ol == GOLD[k].len && memcmp(outbuf, GOLD[k].vis, ol) == 0;
        { uint64_t v = insns(t0, t1);
          h = gold_render(&e, fb, sizeof fb, t, &nl);            /* verification (clear+draw+hash) */
          {   /* timed: layout + draw only, on a cleared 24 px L4 frame */
              static const gae_bfont_t *const f24[2] = {&gae_font_ar_24, &gae_font_lat_24};
              gae_fontset_t fs; gae_surface_t sf; gae_layout_opts_t o; uint32_t nl2;
              gae_fontset_init(&fs, f24, 2);
              gae_surface_init(&sf, fb, sizeof fb, GAE_PX_L4, 576, 288); gae_surface_clear(&sf, 0);
              memset(&o, 0, sizeof o); o.base = GAE_DIR_AUTO_MAJORITY; o.uniform = 1; o.width = 560;
              gae_stack_repaint();
              t0 = ticks(); gae_text_box(&e, &fs, t, strlen(t), &o, &sf, 8, 4, 280, 0, 15, &nl2); t1 = ticks();
              s2 = gae_stack_high_water();
          }
          if (k < NSENT) sum_r += insns(t0, t1);
          ok = ok && h == GOLD[k].hash && nl == GOLD[k].lines;
          if (!ok) fails++;
          if (s1 > st_v) st_v = s1;
          if (s2 > st_r) st_r = s2;
          printf("%-3u %-7s %-10lu %-10lu %-9u %.40s%s\n", (unsigned)k + 1, ok ? "PASS" : "FAIL", (unsigned long)v,
                 (unsigned long)insns(t0, t1), (unsigned)nl, t, strlen(t) > 40 ? "..." : ""); }
    }
    printf("\nself-test vs host golden: %u passed, %d failed\n", (unsigned)(NSENT + NEXTRA) - (unsigned)fails, fails);
    printf("14 sentences total: shape+bidi %lu instr, layout+render %lu instr\n", (unsigned long)sum_v, (unsigned long)sum_r);
    printf("stack high-water (whole stack incl. main+printf frames): shape+bidi %u B, layout+render %u B, idle %u B\n",
           (unsigned)st_v, (unsigned)st_r, (unsigned)base_sw);

    {   /* long text: ~4 KB across paragraphs, full layout of all lines + one screen drawn */
        static const gae_bfont_t *const f[2] = {&gae_font_ar_20, &gae_font_lat_20};
        gae_fontset_t fs; gae_surface_t s; gae_layout_opts_t o; size_t p = 0; long th; uint32_t sw;
        for (int i = 0; p + 120 < sizeof longtxt; i++) {
            const char *t = SENT[i % NSENT]; size_t l = strlen(t);
            memcpy(longtxt + p, t, l); p += l; longtxt[p++] = (i % 4 == 3) ? '\n' : ' ';
        }
        longtxt[p] = 0;
        gae_fontset_init(&fs, f, 2);
        gae_surface_init(&s, fb, sizeof fb, GAE_PX_L4, 576, 288);
        t0 = ticks(); gae_surface_clear(&s, 0); t1 = ticks();
        printf("clear one 576x288 L4 frame (82,944 B): %lu instr\n", (unsigned long)insns(t0, t1));
        memset(&o, 0, sizeof o); o.base = GAE_DIR_RTL; o.uniform = 1; o.width = 560;
        gae_stack_repaint();
        t0 = ticks(); th = gae_text_box(&e, &fs, longtxt, p, &o, &s, 8, 4, 280, 0, 15, &nl); t1 = ticks();
        sw = gae_stack_high_water();
        printf("long text %u bytes @20px: %u lines, %ld px tall, laid out + first screen drawn: %lu instr, stack %u B, clipped %u\n",
               (unsigned)p, (unsigned)nl, th, (unsigned long)insns(t0, t1), (unsigned)sw, (unsigned)s.clipped);
        gae_surface_clear(&s, 0);
        t0 = ticks(); gae_text_box(&e, &fs, longtxt, p, &o, &s, 8, 4, 280, th / 2, 15, &nl); t1 = ticks();
        printf("same text scrolled to the middle: %lu instr\n", (unsigned long)insns(t0, t1));
    }
    {   /* language switch + persistence + notifications + date/time */
        gae_langreg_t r; uint8_t blob[GAE_LANG_BLOB_BYTES]; size_t bl; gae_notifq_t q; char b[96];
        gae_langreg_init(&r);
        gae_langreg_add(&r, "en", "English", GAE_DIR_LTR, 0);
        gae_langreg_add(&r, "ar", "العربية", GAE_DIR_RTL, 0);
        t0 = ticks();
        gae_langreg_set_active(&r, (uint16_t)gae_langreg_find(&r, "ar"));
        gae_langreg_save(&r, blob, sizeof blob, &bl);
        gae_langreg_load(&r, blob, bl);
        t1 = ticks();
        printf("language switch+save+load: %lu instr, active=%s\n", (unsigned long)insns(t0, t1), gae_langreg_active(&r)->code);
        gae_notifq_init(&q);
        t0 = ticks(); gae_notifq_push(&q, "WhatsApp", "أحمد", SENT[4], 1); t1 = ticks();
        printf("notification push (sanitise + direction): %lu instr, dir=%s\n", (unsigned long)insns(t0, t1), q.q[0].dir ? "RTL" : "LTR");
        t0 = ticks(); gae_fmt_date(b, sizeof b, 2026, 12, 12, GAE_FMT_WEEKDAY, 0); gae_fmt_time(b + 60, 36, 10, 30, 0, 0); t1 = ticks();
        printf("date+time format: %lu instr\n", (unsigned long)insns(t0, t1));
    }
    printf("heap used by newlib stdio: %u B (GAE itself uses no heap)\n", (unsigned)gae_heap_used());
    printf("RESULT: %s\n", fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
