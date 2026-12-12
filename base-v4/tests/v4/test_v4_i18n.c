/* v4 regression tests: language registry (Arabic added, never replacing),
 * persistence with CRC, string tables with fallback, notification queue,
 * sanitising, date/time formatting. */
#include "gae_i18n.h"
#include "gae.h"
#include "tcheck.h"
#include <string.h>

static void t_langs(void){
    gae_langreg_t r, r2; uint8_t blob[GAE_LANG_BLOB_BYTES]; size_t bl = 0; int en, ar, zh;
    gae_langreg_init(&r);
    en = gae_langreg_add(&r, "en", "English", GAE_DIR_LTR, GAE_DIGITS_KEEP);
    zh = gae_langreg_add(&r, "zh", "中文", GAE_DIR_LTR, GAE_DIGITS_KEEP);
    ar = gae_langreg_add(&r, "ar", "العربية", GAE_DIR_RTL, GAE_DIGITS_KEEP);
    CK(en >= 0 && zh >= 0 && ar >= 0 && r.count == 3, "3 languages, Arabic added");
    CK(gae_langreg_add(&r, "ar", "x", GAE_DIR_RTL, 0) == ar && r.count == 3 &&
       strcmp(gae_langreg_get(&r, 2)->name, "العربية") == 0, "re-adding returns the same id, nothing replaced");
    CK(gae_langreg_find(&r, "en") == en && gae_langreg_find(&r, "zh") == zh, "existing languages kept");
    CK(strcmp(gae_langreg_active(&r)->code, "en") == 0, "first language active by default");
    CK(gae_langreg_set_active(&r, (uint16_t)ar) == GAE_OK && gae_langreg_active(&r)->dir == GAE_DIR_RTL, "switch to Arabic at runtime");
    CK(gae_langreg_set_active(&r, 999) != GAE_OK && strcmp(gae_langreg_active(&r)->code, "ar") == 0, "bad id keeps active");
    CK(gae_langreg_save(&r, blob, sizeof blob, &bl) == GAE_OK && bl == GAE_LANG_BLOB_BYTES, "save");
    gae_langreg_init(&r2);
    gae_langreg_add(&r2, "en", "English", GAE_DIR_LTR, 0); gae_langreg_add(&r2, "zh", "中文", GAE_DIR_LTR, 0);
    gae_langreg_add(&r2, "ar", "العربية", GAE_DIR_RTL, 0);
    CK(gae_langreg_load(&r2, blob, bl) == GAE_OK && strcmp(gae_langreg_active(&r2)->code, "ar") == 0, "Arabic persists after reboot");
    blob[10] ^= 0x40;
    gae_langreg_set_active(&r2, (uint16_t)en);
    CK(gae_langreg_load(&r2, blob, bl) == GAE_E_STATE && strcmp(gae_langreg_active(&r2)->code, "en") == 0, "corrupt blob rejected, state kept");
    CK(gae_langreg_load(&r2, blob, 3) != GAE_OK, "short blob rejected");
    CK(gae_crc32("123456789", 9) == 0xCBF43926u, "CRC-32 check value");
    for (int i = 3; i < GAE_LANG_MAX; i++) { char c[4] = {'x', (char)('a' + i), 0, 0}; gae_langreg_add(&r, c, c, GAE_DIR_LTR, 0); }
    CK(gae_langreg_add(&r, "zz", "zz", GAE_DIR_LTR, 0) < 0 && r.count == GAE_LANG_MAX, "registry full -> error, nothing evicted");
}

static void t_strings(void){
    static const gae_str_t en[] = {{1, "Settings"}, {2, "Language"}, {3, "Notifications"}};
    static const gae_str_t ar[] = {{1, "الإعدادات"}, {2, "اللغة"}};
    const gae_strtab_t t[2] = {{"en", en, 3}, {"ar", ar, 2}};
    CK(strcmp(gae_str(t, 2, "ar", "en", 1), "الإعدادات") == 0, "Arabic string");
    CK(strcmp(gae_str(t, 2, "ar", "en", 3), "Notifications") == 0, "missing Arabic -> English fallback");
    CK(strcmp(gae_str(t, 2, "en", "en", 2), "Language") == 0, "English string");
    CK(gae_str(t, 2, "fr", "en", 1) != NULL, "unknown language -> fallback");
}

static void t_notif(void){
    gae_notifq_t q; uint32_t id1; char big[600];
    gae_notifq_init(&q);
    id1 = gae_notifq_push(&q, "WhatsApp", "أحمد", "لديك 15 رسالة جديدة من WhatsApp", 100);
    CK(id1 != 0 && q.count == 1, "push");
    CK(gae_notifq_get(&q, 0)->dir == GAE_DIR_RTL, "Arabic notification detected RTL");
    gae_notifq_push(&q, "Mail", "Meeting", "Hello team", 101);
    CK(gae_notifq_get(&q, 0)->dir == GAE_DIR_LTR && strcmp(gae_notifq_get(&q, 0)->title, "Meeting") == 0, "newest first, LTR");
    for (int i = 0; i < 10; i++) gae_notifq_push(&q, "x", "t", "b", 200u + (unsigned)i);
    CK(q.count == GAE_NOTIF_MAX && q.dropped == 4, "overflow drops oldest");
    CK(gae_notifq_remove(&q, id1) != GAE_OK, "dropped id no longer present");
    memset(big, 0, sizeof big);
    for (int i = 0; i + 2 < 599; i += 2) { big[i] = (char)0xD8; big[i + 1] = (char)0xA8; }   /* 299 x ب */
    gae_notifq_push(&q, "app", "title", big, 1);
    {   const gae_notif_t *n = gae_notifq_get(&q, 0); uint32_t cp[300]; size_t nn, off;
        CK(n->truncated && strlen(n->body) < GAE_NOTIF_BODY, "long body truncated");
        CK(gae_utf8_decode_strict(n->body, strlen(n->body), cp, 300, &nn, &off) == GAE_OK, "truncated on UTF-8 boundary"); }
    gae_notifq_push(&q, "a\x01pp", "ti\x1btle", "bad \xFF utf8\ttab\nnl", 2);
    {   const gae_notif_t *n = gae_notifq_get(&q, 0); uint32_t cp[64]; size_t nn, off;
        CK(strchr(n->app, 1) == NULL && strchr(n->title, 0x1b) == NULL, "control chars removed");
        CK(gae_utf8_decode_strict(n->body, strlen(n->body), cp, 64, &nn, &off) == GAE_OK, "invalid UTF-8 replaced");
        CK(strchr(n->body, '\n') != NULL, "newline kept"); }
    CK(gae_notifq_push(&q, NULL, NULL, NULL, 0) != 0, "NULL fields accepted as empty");
}

#define OKS(call, want) ((call) > 0 && strcmp(b, want) == 0)
static void t_fmt(void){
    char b[96];
    CK(OKS(gae_fmt_time(b, sizeof b, 10, 30, 0, GAE_DIGITS_KEEP), "10:30 صباحا"), "10:30 صباحا");
    CK(OKS(gae_fmt_time(b, sizeof b, 19, 5, 0, GAE_DIGITS_KEEP), "07:05 مساء"), "07:05 مساء");
    CK(OKS(gae_fmt_time(b, sizeof b, 7, 30, GAE_FMT_EN, GAE_DIGITS_KEEP), "07:30 AM"), "07:30 AM");
    CK(OKS(gae_fmt_time(b, sizeof b, 0, 0, GAE_FMT_EN, GAE_DIGITS_KEEP), "12:00 AM"), "midnight 12:00 AM");
    CK(OKS(gae_fmt_time(b, sizeof b, 12, 0, GAE_FMT_EN, GAE_DIGITS_KEEP), "12:00 PM"), "noon 12:00 PM");
    CK(OKS(gae_fmt_time(b, sizeof b, 23, 59, GAE_FMT_24H, GAE_DIGITS_KEEP), "23:59"), "24h");
    CK(OKS(gae_fmt_time(b, sizeof b, 10, 30, 0, GAE_DIGITS_ARABIC_INDIC), "١٠:٣٠ صباحا"), "Arabic-Indic digits");
    CK(gae_fmt_time(b, sizeof b, 24, 0, 0, 0) == GAE_E_RANGE, "hour 24 rejected");
    CK(gae_fmt_time(b, 4, 10, 30, 0, 0) == GAE_E_BUFFER, "small buffer");
    CK(gae_fmt_time(NULL, 4, 10, 30, 0, 0) == GAE_E_ARG, "NULL buffer");
    CK(OKS(gae_fmt_date(b, sizeof b, 2026, 12, 12, 0, GAE_DIGITS_KEEP), "12 كانون الأول 2026"), "Iraqi month");
    CK(OKS(gae_fmt_date(b, sizeof b, 2026, 1, 5, 0, GAE_DIGITS_KEEP), "5 كانون الثاني 2026"), "Iraqi January");
    CK(OKS(gae_fmt_date(b, sizeof b, 2026, 12, 12, GAE_FMT_AR_MSA, GAE_DIGITS_KEEP), "12 ديسمبر 2026"), "MSA month");
    CK(OKS(gae_fmt_date(b, sizeof b, 2026, 12, 12, GAE_FMT_EN, GAE_DIGITS_KEEP), "December 12, 2026"), "English date");
    CK(gae_weekday(2026, 12, 12) == 6, "2026-12-12 is Saturday");
    CK(OKS(gae_fmt_date(b, sizeof b, 2026, 12, 12, GAE_FMT_WEEKDAY, GAE_DIGITS_KEEP), "السبت، 12 كانون الأول 2026"), "weekday السبت");
    CK(gae_fmt_date(b, sizeof b, 2026, 2, 30, 0, 0) == GAE_E_RANGE, "Feb 30 rejected");
    CK(gae_fmt_date(b, sizeof b, 2026, 2, 29, 0, 0) == GAE_E_RANGE, "Feb 29 2026 rejected");
    CK(gae_fmt_date(b, sizeof b, 2024, 2, 29, 0, 0) > 0, "leap day 2024 ok");
}

int main(void){
    t_langs(); t_strings(); t_notif(); t_fmt();
    DONE("test_v4_i18n");
}
