#ifndef GAE_DEMO_M55
#define _POSIX_C_SOURCE 199309L
#endif
/* Grandma Arabic Engine v4 - standalone LVGL 9.3 demo (desktop, headless).
 * Renders every demo screen through LVGL's software renderer into a 576x288
 * L8 framebuffer and writes PNG screenshots quantised to 16 grey levels
 * (the G2 panel is driven with 4-bit ink per the bench notes; the real panel
 * colour is green - the PNGs are greyscale). Usage: gae_lvgl_demo OUTDIR
 * With -DGAE_DEMO_M55 the same program runs bare-metal on the emulated
 * Cortex-M55 (arm_target/m55): no files; each frame's CRC-32 is printed so it
 * can be compared with the host run, and timings are executed instructions. */
#include "demo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef GAE_DEMO_M55
#define SYST_CSR (*(volatile uint32_t *)0xE000E010u)
#define SYST_RVR (*(volatile uint32_t *)0xE000E014u)
#define SYST_CVR (*(volatile uint32_t *)0xE000E018u)
extern volatile uint32_t g_systick_wraps;
uint32_t gae_stack_high_water(void); void gae_stack_repaint(void); uint32_t gae_heap_used(void);
static double TPI = 1.0;
static uint64_t ticks(void){ uint32_t w, v; do { w = g_systick_wraps; v = SYST_CVR; } while (w != g_systick_wraps);
                             return (uint64_t)w * 0x1000000u + (0xFFFFFFu - v); }
#define SRAM_ATTR __attribute__((section(".sram")))
#else
#include <time.h>
#define SRAM_ATTR
#endif

gae_engine_t  g_engine;
gae_lv_font_t g_font[4];
gae_langreg_t g_langs;
gae_notifq_t  g_notifs;
static uint8_t engine_arena[GAE_ENGINE_BYTES(1024)];
static gae_fontset_t fsets[4];
SRAM_ATTR static uint8_t lv_buf[DEMO_W * DEMO_H + 64];   /* full-frame L8 draw buffer */
SRAM_ATTR static uint8_t shot[DEMO_W * DEMO_H];

/* ---- text objects ---- */
#define MAXT 96
static gae_lv_text_t tpool[MAXT];
static unsigned tused;
static char tstore[MAXT][256];   /* short texts are copied: callers may pass stack buffers */
lv_obj_t *demo_text(lv_obj_t *par, int f, const char *s, int x, int y, int w, int h, int align, gae_dir_t base){
    gae_lv_text_t *st; lv_obj_t *o;
    if (tused >= MAXT) { fprintf(stderr, "text pool exhausted\n"); exit(3); }
    st = &tpool[tused++]; memset(st, 0, sizeof *st);
    st->engine = &g_engine; st->font = &g_font[f]; st->len = strlen(s);
    if (st->len < sizeof tstore[0]) { memcpy(tstore[tused - 1], s, st->len + 1); st->text = tstore[tused - 1]; }
    else st->text = s;                  /* long texts must be static */
    st->opts.base = base; st->opts.align = (uint8_t)align; st->opts.uniform = 1; st->highlight_line = -1;
    o = gae_lv_text_create(par, st);
    lv_obj_set_pos(o, x, y); lv_obj_set_size(o, w, h);
    lv_obj_set_style_text_color(o, lv_color_white(), 0);
    return o;
}
gae_lv_text_t *demo_text_state(lv_obj_t *o){
    lv_event_dsc_t *d = lv_obj_get_event_dsc(o, 0);
    return d ? (gae_lv_text_t *)lv_event_dsc_get_user_data(d) : NULL;
}

/* ---- display ---- */
static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px){
    int32_t w = lv_area_get_width(a);
    uint32_t stride = lv_draw_buf_width_to_stride((uint32_t)w, LV_COLOR_FORMAT_L8);
    for (int32_t y = a->y1; y <= a->y2; y++) memcpy(shot + y * DEMO_W + a->x1, px + (size_t)(y - a->y1) * stride, (size_t)w);
    lv_display_flush_ready(d);
}
#ifdef GAE_DEMO_M55
static uint32_t tick_cb(void){ return (uint32_t)(ticks() / 250000u); }   /* nominal; only LVGL timers use it */
#else
static uint32_t tick_cb(void){
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}
#endif

/* ---- minimal PNG writer (stored deflate, no compression library) ---- */
static uint32_t crc_tab[256];
static void crc_init(void){ for (uint32_t n = 0; n < 256; n++) { uint32_t c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; crc_tab[n] = c; } }
static uint32_t crc_upd(uint32_t c, const uint8_t *b, size_t n){ while (n--) c = crc_tab[(c ^ *b++) & 0xFF] ^ (c >> 8); return c; }
static void be32(uint8_t *p, uint32_t v){ p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void chunk(FILE *f, const char *type, const uint8_t *d, uint32_t n){
    uint8_t h[8]; uint32_t c; be32(h, n); memcpy(h + 4, type, 4); fwrite(h, 1, 8, f);
    if (n) fwrite(d, 1, n, f);
    c = crc_upd(0xFFFFFFFFu, (const uint8_t *)type, 4); c = crc_upd(c, d, n) ^ 0xFFFFFFFFu; be32(h, c); fwrite(h, 1, 4, f);
}
static int write_png(const char *path, const uint8_t *g, int w, int h){
    static uint8_t raw[(DEMO_W + 1) * DEMO_H], z[(DEMO_W + 1) * DEMO_H + 4096];
    size_t rn = 0, zn = 0, off; uint32_t a = 1, b = 0; uint8_t ihdr[13]; FILE *f;
    for (int y = 0; y < h; y++) { raw[rn++] = 0; for (int x = 0; x < w; x++) raw[rn++] = (uint8_t)((g[y * w + x] >> 4) * 17); }
    z[zn++] = 0x78; z[zn++] = 0x01;
    for (off = 0; off < rn;) {
        size_t n = rn - off > 65535 ? 65535 : rn - off;
        z[zn++] = off + n == rn; z[zn++] = (uint8_t)n; z[zn++] = (uint8_t)(n >> 8); z[zn++] = (uint8_t)~n; z[zn++] = (uint8_t)(~n >> 8);
        memcpy(z + zn, raw + off, n); zn += n; off += n;
    }
    for (size_t i = 0; i < rn; i++) { a = (a + raw[i]) % 65521u; b = (b + a) % 65521u; }
    be32(z + zn, (b << 16) | a); zn += 4;
    if (!(f = fopen(path, "wb"))) return -1;
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    be32(ihdr, (uint32_t)w); be32(ihdr + 4, (uint32_t)h); ihdr[8] = 8; ihdr[9] = 0; ihdr[10] = ihdr[11] = ihdr[12] = 0;
    chunk(f, "IHDR", ihdr, 13); chunk(f, "IDAT", z, (uint32_t)zn); chunk(f, "IEND", NULL, 0);
    return fclose(f);
}

#ifdef GAE_DEMO_M55
static double now_ms(void){ return (double)ticks() / TPI; }   /* executed instructions, not ms */
#define TIME_UNIT "instr"
#define TIME_FMT  "%.0f"
#else
static double now_ms(void){ struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6; }
#define TIME_UNIT "ms"
#define TIME_FMT  "%.2f"
#endif

int main(int argc, char **argv){
#ifdef GAE_DEMO_M55
    const char *out = ".";      /* bare metal: startup calls main() without arguments */
#else
    const char *out = argc > 1 ? argv[1] : ".";
#endif
    static const gae_bfont_t *const fl[4][2] = {{&gae_font_ar_16, &gae_font_lat_16}, {&gae_font_ar_20, &gae_font_lat_20},
                                               {&gae_font_ar_24, &gae_font_lat_24}, {&gae_font_ar_32, &gae_font_lat_32}};
    lv_display_t *disp; char path[512]; FILE *rep;
    crc_init();
#ifdef GAE_DEMO_M55
    {   uint64_t a, b; uint32_t n = 2000000u;
        SYST_RVR = 0xFFFFFFu; SYST_CVR = 0; g_systick_wraps = 0; SYST_CSR = 7u;
        a = ticks(); __asm__ volatile("1: subs %0, %0, #1\n bne 1b" : "+r"(n) :: "cc"); b = ticks();
        TPI = (double)(b - a) / 4000000.0; }
    (void)argc; (void)argv; (void)write_png;
#endif
    if (gae_engine_init(&g_engine, engine_arena, sizeof engine_arena) != GAE_OK) return 2;
    for (int i = 0; i < 4; i++) { gae_fontset_init(&fsets[i], fl[i], 2); gae_lv_font_init(&g_font[i], &fsets[i]); }
    /* languages: English + Chinese already present; Arabic ADDED (never replacing) */
    gae_langreg_init(&g_langs);
    gae_langreg_add(&g_langs, "en", "English", GAE_DIR_LTR, GAE_DIGITS_KEEP);
    gae_langreg_add(&g_langs, "de", "Deutsch", GAE_DIR_LTR, GAE_DIGITS_KEEP);
    gae_langreg_add(&g_langs, "fr", "Français", GAE_DIR_LTR, GAE_DIGITS_KEEP);
    gae_langreg_add(&g_langs, "ar", "العربية", GAE_DIR_RTL, GAE_DIGITS_KEEP);
    {   /* persist the choice and load it back, as after a reboot */
        uint8_t blob[GAE_LANG_BLOB_BYTES]; size_t bl; gae_langreg_t boot = g_langs;
        gae_langreg_set_active(&g_langs, (uint16_t)gae_langreg_find(&g_langs, "ar"));
        gae_langreg_save(&g_langs, blob, sizeof blob, &bl);
        gae_langreg_set_active(&boot, (uint16_t)gae_langreg_find(&boot, "en"));
        if (gae_langreg_load(&boot, blob, bl) != GAE_OK || strcmp(gae_langreg_active(&boot)->code, "ar")) return 4;
        g_langs = boot;
    }
    gae_notifq_init(&g_notifs);
    gae_notifq_push(&g_notifs, "Mail", "Dr. Smith", "Hello مصطفى, the lab report is due on 2026/12/12.", 1);
    gae_notifq_push(&g_notifs, "التقويم", "تذكير", "موعد المحاضرة الساعة 10:30 صباحا في القاعة (4)", 2);
    gae_notifq_push(&g_notifs, "WhatsApp", "أحمد", "لديك 15 رسالة جديدة من WhatsApp", 3);

    lv_init();
    lv_tick_set_cb(tick_cb);
    disp = lv_display_create(DEMO_W, DEMO_H);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_L8);
    lv_display_set_buffers(disp, lv_buf, NULL, sizeof lv_buf, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, flush_cb);

#ifdef GAE_DEMO_M55
    rep = stdout;
    fprintf(rep, "LVGL %d.%d.%d, %dx%d L8, render mode FULL, emulated Cortex-M55 (%s, G2 memory caps); times are executed instructions, NOT cycles\n",
            LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH, DEMO_W, DEMO_H,
#ifdef GAE_UART_OUT
            "Renode 1.17.0"
#else
            "QEMU mps3-an547"
#endif
            );
#else
    snprintf(path, sizeof path, "%s/lvgl_demo_report.txt", out);
    rep = fopen(path, "w");
    if (!rep) return 5;
    fprintf(rep, "LVGL %d.%d.%d, %dx%d L8, render mode FULL, host build (timings are host-only, not device)\n",
            LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH, DEMO_W, DEMO_H);
#endif
    for (unsigned s = 0; s < DEMO_NSCREENS; s++) {
        const demo_screen_t *ds = &DEMO_SCREENS[s];
        lv_obj_t *scr = lv_obj_create(NULL);
        double t0, t1; lv_mem_monitor_t mm;
        unsigned t_first = tused;
        lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
        lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
        ds->build(scr);
        lv_screen_load(scr);
        for (int step = 0; step < ds->steps; step++) {
            if (step && ds->after) { ds->after(scr, step); }
            t0 = now_ms(); lv_obj_invalidate(scr); lv_refr_now(disp); t1 = now_ms();
            if (step == 0 && ds->after) { ds->after(scr, 0); t0 = now_ms(); lv_obj_invalidate(scr); lv_refr_now(disp); t1 = now_ms(); }
            if (ds->steps > 1) snprintf(path, sizeof path, "%s/%s_%d.png", out, ds->name, step + 1);
            else snprintf(path, sizeof path, "%s/%s.png", out, ds->name);
#ifndef GAE_DEMO_M55
            if (write_png(path, shot, DEMO_W, DEMO_H)) return 6;
#endif
            lv_mem_monitor(&mm);
            {   unsigned lines = 0; for (unsigned k = t_first; k < tused; k++) lines += tpool[k].lines;
                uint8_t q[DEMO_W]; uint32_t crc = 0xFFFFFFFFu;
                for (int y = 0; y < DEMO_H; y++) {      /* CRC of the 16-level image the PNG holds */
                    for (int x = 0; x < DEMO_W; x++) q[x] = (uint8_t)((shot[y * DEMO_W + x] >> 4) * 17);
                    crc = crc_upd(crc, q, DEMO_W); }
                fprintf(rep, "%-34s render " TIME_FMT " " TIME_UNIT ", text objects %u, lines %u, lv_mem used %u / %u B (max %u), frame crc32 %08lx\n",
                        path + strlen(out) + 1, t1 - t0, tused - t_first, lines,
                        (unsigned)(mm.total_size - mm.free_size), (unsigned)mm.total_size, (unsigned)mm.max_used,
                        (unsigned long)(crc ^ 0xFFFFFFFFu)); }
        }
        lv_obj_delete(scr);
        tused = t_first;
    }
#ifdef GAE_DEMO_M55
    printf("stack high-water (whole stack) %u B, newlib heap %u B, GAE heap 0 B\nRESULT: DONE\n",
           (unsigned)gae_stack_high_water(), (unsigned)gae_heap_used());
#else
    fclose(rep);
    printf("screens written to %s\n", out);
#endif
    return 0;
}
