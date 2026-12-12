/* Grandma Arabic Engine v4 - LVGL 9.3 demo screens (576x288).
 * All text is laid out at runtime by GAE (no pre-rendered sentence images). */
#include "demo.h"
#include <stdio.h>
#include <string.h>

enum { S_SETTINGS = 1, S_LANGUAGE, S_NOTIFS, S_BRIGHT, S_ABOUT, S_BT, S_HOME, S_LECTURE, S_TELE, S_DATETIME, S_LONG };
static const gae_str_t STR_EN[] = {
    {S_SETTINGS, "Settings"}, {S_LANGUAGE, "Language"}, {S_NOTIFS, "Notifications"}, {S_BRIGHT, "Brightness"},
    {S_ABOUT, "About"}, {S_BT, "Bluetooth"}, {S_HOME, "Home"}, {S_LECTURE, "Lecture"}, {S_TELE, "Teleprompter"},
    {S_DATETIME, "Date & time"}, {S_LONG, "Reader"}};
static const gae_str_t STR_AR[] = {
    {S_SETTINGS, "الإعدادات"}, {S_LANGUAGE, "اللغة"}, {S_NOTIFS, "الإشعارات"}, {S_BRIGHT, "السطوع"},
    {S_ABOUT, "حول الجهاز"}, {S_BT, "البلوتوث"}, {S_HOME, "الرئيسية"}, {S_LECTURE, "المحاضرة"}, {S_TELE, "الملقن"},
    {S_DATETIME, "التاريخ والوقت"}};               /* S_LONG missing on purpose: falls back to English */
static const gae_strtab_t TABS[2] = {{"en", STR_EN, 11}, {"ar", STR_AR, 10}};
const char *demo_str(uint16_t id){ return gae_str(TABS, 2, gae_langreg_active(&g_langs)->code, "en", id); }
static int ui_rtl(void){ return gae_langreg_active(&g_langs)->dir == GAE_DIR_RTL; }

static void hline(lv_obj_t *p, int y){
    lv_obj_t *o = lv_obj_create(p); lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, 8, y); lv_obj_set_size(o, DEMO_W - 16, 1);
    lv_obj_set_style_bg_color(o, lv_color_hex(0x606060), 0); lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
}
static lv_obj_t *frame(lv_obj_t *p, int x, int y, int w, int h){
    lv_obj_t *o = lv_obj_create(p); lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y); lv_obj_set_size(o, w, h);
    lv_obj_set_style_border_width(o, 1, 0); lv_obj_set_style_border_color(o, lv_color_hex(0x808080), 0);
    lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0); lv_obj_set_style_radius(o, 8, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}
static void title(lv_obj_t *scr, uint16_t id){
    int al = ui_rtl() ? GAE_ALIGN_RIGHT : GAE_ALIGN_LEFT;
    demo_text(scr, F24, demo_str(id), 12, 4, DEMO_W - 24, 36, al, ui_rtl() ? GAE_DIR_RTL : GAE_DIR_LTR);
    hline(scr, 42);
}

/* ---------- home ---------- */
static void home(lv_obj_t *scr){
    char t[48], d[80], line[96];
    gae_fmt_time(t, sizeof t, 10, 30, 0, GAE_DIGITS_KEEP);
    gae_fmt_date(d, sizeof d, 2026, 12, 12, GAE_FMT_WEEKDAY, GAE_DIGITS_KEEP);
    demo_text(scr, F32, t, 8, 6, DEMO_W - 16, 44, GAE_ALIGN_CENTER, GAE_DIR_RTL);
    demo_text(scr, F20, d, 8, 50, DEMO_W - 16, 30, GAE_ALIGN_CENTER, GAE_DIR_RTL);
    hline(scr, 86);
    demo_text(scr, F24, "مرحبا بكم في عالم الجدة", 8, 94, DEMO_W - 16, 38, GAE_ALIGN_CENTER, GAE_DIR_RTL);
    snprintf(line, sizeof line, "%s", "لديك 15 رسالة جديدة من WhatsApp");
    demo_text(scr, F20, line, 16, 140, DEMO_W - 32, 30, GAE_ALIGN_START, GAE_DIR_AUTO_MAJORITY);
    demo_text(scr, F20, "Bluetooth متصل بنسبة 85%", 16, 172, DEMO_W - 32, 30, GAE_ALIGN_START, GAE_DIR_AUTO_MAJORITY);
    demo_text(scr, F20, "موعد المحاضرة الساعة 10:30 صباحا", 16, 204, DEMO_W - 32, 30, GAE_ALIGN_START, GAE_DIR_AUTO_MAJORITY);
    demo_text(scr, F16, "Hello مصطفى كيف حالك اليوم؟", 16, 246, DEMO_W - 32, 30, GAE_ALIGN_START, GAE_DIR_LTR);
}

/* ---------- settings (UI language = Arabic) ---------- */
static void settings(lv_obj_t *scr){
    static const uint16_t items[] = {S_LANGUAGE, S_NOTIFS, S_BT, S_BRIGHT, S_ABOUT};
    static const char *vals[] = {NULL, "مفعلة", "متصل 85%", "70%", "v4.0.0"};
    title(scr, S_SETTINGS);
    for (unsigned i = 0; i < 5; i++) {
        int y = 50 + (int)i * 46;
        lv_obj_t *f = frame(scr, 12, y, DEMO_W - 24, 42);
        const char *v = vals[i] ? vals[i] : gae_langreg_active(&g_langs)->name;
        if (i == 0) lv_obj_set_style_border_width(f, 2, 0), lv_obj_set_style_border_color(f, lv_color_white(), 0);
        demo_text(f, F20, demo_str(items[i]), 12, 6, DEMO_W - 48, 32, ui_rtl() ? GAE_ALIGN_RIGHT : GAE_ALIGN_LEFT, ui_rtl() ? GAE_DIR_RTL : GAE_DIR_LTR);
        demo_text(f, F20, v, 12, 6, DEMO_W - 48, 32, ui_rtl() ? GAE_ALIGN_LEFT : GAE_ALIGN_RIGHT, GAE_DIR_AUTO_MAJORITY);
    }
}

/* ---------- language picker: Arabic added as an extra language ---------- */
static void language(lv_obj_t *scr){
    title(scr, S_LANGUAGE);
    for (unsigned i = 0; i < g_langs.count && i < 5; i++) {
        const gae_language_t *l = gae_langreg_get(&g_langs, i);
        int y = 50 + (int)i * 46, sel = i == g_langs.active;
        lv_obj_t *f = frame(scr, 12, y, DEMO_W - 24, 42);
        char code[24];
        if (sel) { lv_obj_set_style_bg_color(f, lv_color_hex(0x303030), 0); lv_obj_set_style_bg_opa(f, LV_OPA_COVER, 0);
                   lv_obj_set_style_border_color(f, lv_color_white(), 0); lv_obj_set_style_border_width(f, 2, 0); }
        demo_text(f, F20, l->name, 12, 6, DEMO_W - 48, 32, l->dir == GAE_DIR_RTL ? GAE_ALIGN_RIGHT : GAE_ALIGN_LEFT, (gae_dir_t)l->dir);
        snprintf(code, sizeof code, "%s%s", sel ? "> " : "", l->code);
        demo_text(f, F16, code, 12, 10, DEMO_W - 48, 28, l->dir == GAE_DIR_RTL ? GAE_ALIGN_LEFT : GAE_ALIGN_RIGHT, GAE_DIR_LTR);
    }
}

/* ---------- notifications (dynamic queue, mixed directions) ---------- */
static void notifs(lv_obj_t *scr){
    title(scr, S_NOTIFS);
    for (unsigned i = 0; i < 3; i++) {
        const gae_notif_t *n = gae_notifq_get(&g_notifs, i);
        lv_obj_t *f; int y = 48 + (int)i * 80; int al;
        char head[128];
        if (!n) break;
        f = frame(scr, 10, y, DEMO_W - 20, 76);
        al = n->dir == GAE_DIR_RTL ? GAE_ALIGN_RIGHT : GAE_ALIGN_LEFT;
        snprintf(head, sizeof head, "%s · %s", n->app, n->title);
        demo_text(f, F16, head, 10, 4, DEMO_W - 40, 24, al, (gae_dir_t)n->dir);
        demo_text(f, F20, n->body, 10, 28, DEMO_W - 40, 44, al, (gae_dir_t)n->dir);
    }
}

/* ---------- lecture ---------- */
static void lecture(lv_obj_t *scr){
    demo_text(scr, F24, "جامعة النهرين – كلية هندسة المعلومات", 8, 4, DEMO_W - 16, 36, GAE_ALIGN_CENTER, GAE_DIR_RTL);
    demo_text(scr, F20, "الأستاذ مصطفى علي عبدالكريم", 8, 40, DEMO_W - 16, 30, GAE_ALIGN_CENTER, GAE_DIR_RTL);
    hline(scr, 74);
    demo_text(scr, F20,
        "المحاضرة الثالثة: معالجة النصوص العربية في الأنظمة المدمجة. "
        "نراجع اليوم خوارزمية ثنائية الاتجاه (UAX #9) وتشكيل الحروف، "
        "ونقيس الذاكرة المستخدمة على معالج Cortex-M55 بسرعة 250 MHz تقريبا. "
        "الواجب: المادة (40) من القانون رقم (23) لسنة 2008.",
        12, 80, DEMO_W - 24, 170, GAE_ALIGN_START, GAE_DIR_RTL);
    hline(scr, 254);
    demo_text(scr, F16, "موعد المحاضرة الساعة 10:30 صباحا · القاعة 4", 12, 258, DEMO_W - 24, 28, GAE_ALIGN_START, GAE_DIR_RTL);
}

/* ---------- teleprompter (32 px, current line highlighted, scrolling) ---------- */
static lv_obj_t *tele_obj;
static void tele(lv_obj_t *scr){
    gae_lv_text_t *st;
    tele_obj = demo_text(scr, F32,
        "السلام عليكم ورحمة الله وبركاته. أهلا وسهلا بكم في محاضرة اليوم عن وزارة التعليم العالي "
        "والبحث العلمي ودورها في دعم الجامعات العراقية، وسنتحدث عن النتيجة (ناجح) اليوم.",
        16, 8, DEMO_W - 32, DEMO_H - 16, GAE_ALIGN_CENTER, GAE_DIR_RTL);
    st = demo_text_state(tele_obj);
    st->highlight_line = 1;
}
static void tele_after(lv_obj_t *scr, int step){
    gae_lv_text_t *st = demo_text_state(tele_obj); (void)scr;
    st->highlight_line = 1 + step;
    gae_lv_text_scroll_to(tele_obj, step * 48);
}

/* ---------- date and time ---------- */
static void datetime(lv_obj_t *scr){
    char b[96];
    title(scr, S_DATETIME);
    gae_fmt_date(b, sizeof b, 2026, 12, 12, GAE_FMT_WEEKDAY, GAE_DIGITS_KEEP);
    demo_text(scr, F24, b, 12, 50, DEMO_W - 24, 36, GAE_ALIGN_START, GAE_DIR_RTL);
    gae_fmt_date(b, sizeof b, 2026, 12, 12, GAE_FMT_WEEKDAY | GAE_FMT_AR_MSA, GAE_DIGITS_ARABIC_INDIC);
    demo_text(scr, F24, b, 12, 90, DEMO_W - 24, 36, GAE_ALIGN_START, GAE_DIR_RTL);
    gae_fmt_date(b, sizeof b, 2026, 12, 12, GAE_FMT_WEEKDAY | GAE_FMT_EN, GAE_DIGITS_KEEP);
    demo_text(scr, F24, b, 12, 130, DEMO_W - 24, 36, GAE_ALIGN_START, GAE_DIR_LTR);
    demo_text(scr, F24, "التاريخ 2026/12/12 والوقت 07:30 AM", 12, 176, DEMO_W - 24, 36, GAE_ALIGN_START, GAE_DIR_RTL);
    gae_fmt_time(b, sizeof b, 19, 45, 0, GAE_DIGITS_KEEP);
    demo_text(scr, F32, b, 12, 222, (DEMO_W - 24) / 2, 50, GAE_ALIGN_CENTER, GAE_DIR_RTL);
    gae_fmt_time(b, sizeof b, 19, 45, GAE_FMT_24H, GAE_DIGITS_ARABIC_INDIC);
    demo_text(scr, F32, b, 12 + (DEMO_W - 24) / 2, 222, (DEMO_W - 24) / 2, 50, GAE_ALIGN_CENTER, GAE_DIR_RTL);
}

/* ---------- long text reader with scrollbar ---------- */
static lv_obj_t *long_obj, *long_bar;
static char long_text[6000];
static void longtext(lv_obj_t *scr){
    static const char *const P[] = {
        "السلام عليكم ورحمة الله وبركاته", "وزارة التعليم العالي والبحث العلمي",
        "جامعة النهرين – كلية هندسة المعلومات", "النتيجة (ناجح) اليوم", "السعر 12.50 دولار",
        "خصم 85% حتى نهاية الأسبوع", "المادة (40) من القانون رقم (23) لسنة 2008",
        "Hello مصطفى كيف حالك اليوم؟", "لديك 15 رسالة جديدة من WhatsApp",
        "بِسْمِ اللَّهِ الرَّحْمَٰنِ الرَّحِيمِ", "كتابٌ جميلٌ وقلمًا جديدًا"};
    size_t o = 0;
    for (int r = 0; r < 4; r++) for (unsigned i = 0; i < sizeof P / sizeof P[0]; i++) {
        size_t l = strlen(P[i]); if (o + l + 3 >= sizeof long_text) break;
        memcpy(long_text + o, P[i], l); o += l; long_text[o++] = (i % 3 == 2) ? '\n' : ' ';
    }
    long_text[o] = 0;
    title(scr, S_LONG);
    long_obj = demo_text(scr, F20, long_text, 14, 48, DEMO_W - 36, DEMO_H - 54, GAE_ALIGN_START, GAE_DIR_RTL);
    long_bar = lv_obj_create(scr); lv_obj_remove_style_all(long_bar);
    lv_obj_set_style_bg_color(long_bar, lv_color_hex(0xA0A0A0), 0); lv_obj_set_style_bg_opa(long_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(long_bar, 2, 0);
    lv_obj_set_pos(long_bar, 4, 48); lv_obj_set_size(long_bar, 4, 40);
}
static void long_after(lv_obj_t *scr, int step){
    gae_lv_text_t *st = demo_text_state(long_obj); int vis = DEMO_H - 54, y;
    (void)scr;
    gae_lv_text_scroll_to(long_obj, step * (st->text_h - vis) / 2);
    if (st->text_h > vis) {
        int bh = vis * vis / st->text_h; if (bh < 12) bh = 12;
        y = 48 + (vis - bh) * st->scroll / (st->text_h - vis);
        lv_obj_set_pos(long_bar, 4, y); lv_obj_set_size(long_bar, 4, bh);
    }
}

/* ---------- English UI with Arabic content + stock lv_label on the GAE font ---------- */
static void english_ui(lv_obj_t *scr){
    lv_obj_t *lab;
    uint16_t en = (uint16_t)gae_langreg_find(&g_langs, "en"), ar = (uint16_t)gae_langreg_find(&g_langs, "ar");
    gae_langreg_set_active(&g_langs, en);
    lab = lv_label_create(scr);                         /* stock LVGL label, GAE bitmap font as lv_font_t */
    lv_obj_set_style_text_font(lab, &g_font[F24].font, 0);
    lv_obj_set_style_text_color(lab, lv_color_white(), 0);
    lv_label_set_text(lab, demo_str(S_NOTIFS));
    lv_obj_set_pos(lab, 12, 8);
    hline(scr, 42);
    demo_text(scr, F16, "UI language: English · content language detected per message", 12, 48, DEMO_W - 24, 24, GAE_ALIGN_LEFT, GAE_DIR_LTR);
    demo_text(scr, F20, "WhatsApp · أحمد: لديك 15 رسالة جديدة من WhatsApp", 12, 80, DEMO_W - 24, 32, GAE_ALIGN_START, GAE_DIR_AUTO_MAJORITY);
    demo_text(scr, F20, "Calendar · Lecture at 10:30 AM in room 4", 12, 116, DEMO_W - 24, 32, GAE_ALIGN_START, GAE_DIR_AUTO_MAJORITY);
    demo_text(scr, F20, "SMS · السعر 12.50 دولار، خصم 85% حتى نهاية الأسبوع", 12, 152, DEMO_W - 24, 64, GAE_ALIGN_START, GAE_DIR_AUTO_MAJORITY);
    demo_text(scr, F20, "Mail · Hello مصطفى كيف حالك اليوم؟", 12, 222, DEMO_W - 24, 32, GAE_ALIGN_START, GAE_DIR_AUTO_MAJORITY);
    gae_langreg_set_active(&g_langs, ar);
}

/* ---------- all 14 sentences at 16 px ---------- */
static void sentences16(lv_obj_t *scr){
    static const char *const S[] = {
        "مرحبا بكم في عالم الجدة", "جامعة النهرين – كلية هندسة المعلومات", "الأستاذ مصطفى علي عبدالكريم",
        "موعد المحاضرة الساعة 10:30 صباحا", "لديك 15 رسالة جديدة من WhatsApp", "Bluetooth متصل بنسبة 85%",
        "Hello مصطفى كيف حالك اليوم؟", "التاريخ 2026/12/12 والوقت 07:30 AM", "السلام عليكم ورحمة الله وبركاته",
        "وزارة التعليم العالي والبحث العلمي", "النتيجة (ناجح) اليوم", "السعر 12.50 دولار",
        "خصم 85% حتى نهاية الأسبوع", "المادة (40) من القانون رقم (23) لسنة 2008"};
    for (unsigned i = 0; i < 14; i++) {
        int col = i < 7 ? 1 : 0, row = (int)(i % 7);
        demo_text(scr, F16, S[i], 6 + col * (DEMO_W / 2), 4 + row * 40, DEMO_W / 2 - 12, 38, GAE_ALIGN_START, GAE_DIR_AUTO_MAJORITY);
    }
}

const demo_screen_t DEMO_SCREENS[] = {
    {"01_home", home, NULL, 1},
    {"02_settings_ar", settings, NULL, 1},
    {"03_language_picker", language, NULL, 1},
    {"04_notifications", notifs, NULL, 1},
    {"05_english_ui_arabic_content", english_ui, NULL, 1},
    {"06_lecture", lecture, NULL, 1},
    {"07_teleprompter", tele, tele_after, 2},
    {"08_date_time", datetime, NULL, 1},
    {"09_long_text", longtext, long_after, 3},
    {"10_sentences_16px", sentences16, NULL, 1},
};
const unsigned DEMO_NSCREENS = sizeof DEMO_SCREENS / sizeof DEMO_SCREENS[0];
