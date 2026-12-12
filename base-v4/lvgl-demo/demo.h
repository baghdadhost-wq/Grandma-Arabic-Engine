#ifndef GAE_LVGL_DEMO_H
#define GAE_LVGL_DEMO_H
#include "lvgl.h"
#include "gae_lvgl.h"
#include "gae_i18n.h"
#include "gae_fonts.h"
#define DEMO_W 576   /* G2 canvas size from G2-Hardware-Bench (not measured on a device) */
#define DEMO_H 288
extern gae_engine_t  g_engine;
extern gae_lv_font_t g_font[4];          /* 16, 20, 24, 32 px */
extern gae_langreg_t g_langs;
extern gae_notifq_t  g_notifs;
enum { F16, F20, F24, F32 };
lv_obj_t *demo_text(lv_obj_t *par, int f, const char *s, int x, int y, int w, int h, int align, gae_dir_t base);
gae_lv_text_t *demo_text_state(lv_obj_t *o);
const char *demo_str(uint16_t id);
typedef struct { const char *name; void (*build)(lv_obj_t *scr); void (*after)(lv_obj_t *scr, int step); int steps; } demo_screen_t;
extern const demo_screen_t DEMO_SCREENS[];
extern const unsigned DEMO_NSCREENS;
#endif
