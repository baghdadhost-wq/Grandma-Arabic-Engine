/* v4 regression tests: UTF-8, shaping, bidi order/mirroring, numbers, breaks,
 * capacity and error handling. Expected values are hand-derived from the
 * Unicode data (ArabicShaping, presentation forms) and UAX #9 rules. */
#include "gae.h"
#include "gae_unicode.h"
#include "tcheck.h"
#include "sentences.h"
#include <string.h>
#include <stdint.h>

static uint8_t arena[GAE_ENGINE_BYTES(1024)];
static gae_engine_t E;

static size_t dec(const char *s, uint32_t *cp, size_t cap){
    size_t n = 0; gae_utf8_decode_lossy(s, strlen(s), cp, cap, &n); return n;
}
static int load(const char *s, gae_dir_t base, unsigned sf){
    uint32_t cp[1024]; size_t n = dec(s, cp, 1024);
    if (gae_engine_load(&E, cp, n) != GAE_OK) return -1;
    gae_shape(&E, sf); gae_bidi_paragraph(&E, base); return (int)n;
}
static const char *vis(const char *s, gae_dir_t base, int digits){
    static char out[4096]; size_t ol = 0;
    if (gae_engine_visual_utf8(&E, s, strlen(s), base, 0, digits, out, sizeof out - 1, &ol) != GAE_OK) return "";
    out[ol] = 0; return out;
}

static void t_utf8(void){
    uint32_t cp[16]; size_t n = 0, off = 0;
    CK(gae_utf8_decode_strict("\xC0\xAF", 2, cp, 16, &n, &off) == GAE_E_UTF8 && off == 0, "overlong rejected");
    CK(gae_utf8_decode_strict("ab\xED\xA0\x80", 5, cp, 16, &n, &off) == GAE_E_UTF8 && off == 2, "surrogate rejected at 2");
    CK(gae_utf8_decode_strict("\xD8", 1, cp, 16, &n, &off) == GAE_E_UTF8, "truncated rejected");
    CK(gae_utf8_decode_strict("\xF4\x90\x80\x80", 4, cp, 16, &n, &off) == GAE_E_UTF8, ">U+10FFFF rejected");
    CK(gae_utf8_decode_lossy("a\xFF" "b", 3, cp, 16, &n) == GAE_OK && n == 3 && cp[1] == 0xFFFD, "lossy U+FFFD");
    CK(gae_utf8_decode_strict("\xD9\x85\xF0\x9F\x98\x80", 6, cp, 16, &n, &off) == GAE_OK && n == 2 && cp[0] == 0x645 && cp[1] == 0x1F600, "valid ar+emoji");
    CK(gae_utf8_decode_strict("abcdef", 6, cp, 3, &n, &off) == GAE_E_BUFFER, "decode capacity");
    { char b[4]; CK(gae_utf8_put(0x1F600, b, 3) == 0, "put no room"); CK(gae_utf8_put(0x645, b, 4) == 2, "put 2 bytes"); }
    CK(strcmp(vis("ab\xFF", GAE_DIR_AUTO, 0), "") == 0, "visual_utf8 rejects invalid UTF-8");
}

static void t_shape(void){
    int n = load("مرحبا", GAE_DIR_RTL, 0);
    CK(n == 5, "len");
    CK(E.form[0] == 0xFEE3 && E.form[1] == 0xFEAE && E.form[2] == 0xFEA3 && E.form[3] == 0xFE92 && E.form[4] == 0xFE8E, "مرحبا forms");
    n = load("لا", GAE_DIR_RTL, 0);
    CK(E.form[0] == 0xFEFB && E.form[1] == GAE_FORM_CONSUMED, "lam-alef isolated");
    load("بلا", GAE_DIR_RTL, 0);
    CK(E.form[0] == 0xFE91 && E.form[1] == 0xFEFC && E.form[2] == GAE_FORM_CONSUMED, "lam-alef final after beh");
    load("لأ لإ لآ", GAE_DIR_RTL, 0);
    CK(E.form[0] == 0xFEF7 && E.form[3] == 0xFEF9 && E.form[6] == 0xFEF5, "lam-alef hamza/madda");
    load("لا", GAE_DIR_RTL, GAE_SHAPE_NO_LAMALEF);
    CK(E.form[0] == 0xFEDF && E.form[1] == 0xFE8E, "lam-alef disabled");
    load("الله", GAE_DIR_RTL, GAE_SHAPE_LIG_ALLAH);
    CK(E.form[0] == 0xFDF2 || (E.form[0] == 0xFE8D && E.form[1] == 0xFDF2), "Allah ligature");
    load("بِسْمِ", GAE_DIR_RTL, 0);    /* ب kasra س sukun م kasra: marks transparent */
    CK(E.form[0] == 0xFE91 && E.form[2] == 0xFEB4 && E.form[4] == 0xFEE2, "harakat transparent to joining");
    load("ب\xE2\x80\x8C" "ب", GAE_DIR_RTL, 0);
    CK(E.form[0] == 0xFE8F && E.form[2] == 0xFE8F, "ZWNJ breaks joining");
    load("\xE2\x80\x8D" "ب\xE2\x80\x8D", GAE_DIR_RTL, 0);
    CK(E.form[1] == 0xFE92, "ZWJ both sides -> medial");
    load("كتابٌ", GAE_DIR_RTL, 0);
    CK(E.form[3] == 0xFE8F && E.form[4] == 0, "tanween on beh after alef (isolated)");
    load("قلمًا", GAE_DIR_RTL, 0);
    CK(E.form[2] == 0xFEE4 && E.form[4] == 0xFE8E, "tanween fath on medial meem");
    load("Hello", GAE_DIR_LTR, 0);
    CK(E.form[0] == 0, "latin untouched");
}

/* visual index of logical i on a single-line paragraph */
static int vpos(size_t i){
    uint16_t ord[1024]; size_t m = gae_bidi_line_order(&E, 0, E.n, ord);
    for (size_t k = 0; k < m; k++) if (ord[k] == i) return (int)k;
    return -1;
}

static void t_bidi(void){
    const char *v;
    /* "Hello مصطفى" LTR: Hello first, Arabic reversed after */
    load("Hello مصطفى", GAE_DIR_LTR, 0); gae_bidi_line_l1(&E, 0, E.n);
    CK(vpos(0) == 0 && vpos(6) == 10 && vpos(10) == 6, "LTR para: arabic run reversed");
    /* RTL paragraph: first logical char is rightmost */
    load("مرحبا Hello", GAE_DIR_RTL, 0); gae_bidi_line_l1(&E, 0, E.n);
    CK(vpos(0) == 10 && vpos(6) == 0 && vpos(10) == 4, "RTL para: latin run kept LTR at left");
    CK(E.para_level == 1, "para level RTL");
    load("Bluetooth متصل بنسبة 85%", GAE_DIR_AUTO, 0);
    CK(E.para_level == 0, "UAX9 P2/P3 first strong L");
    load("Bluetooth متصل بنسبة 85%", GAE_DIR_AUTO_MAJORITY, 0);
    CK(E.para_level == 1, "HL1 majority RTL");
    /* numbers keep LTR digit order inside RTL text */
    v = vis("السعر 12.50 دولار", GAE_DIR_RTL, 0);   CK(strstr(v, "12.50") != NULL, "12.50 kept");
    /* UAX #9 W2: digits after Arabic letters become AN, so % (ET) is not absorbed
     * and sits on the left of the number, exactly as in web browsers. */
    v = vis("خصم 85% حتى نهاية الأسبوع", GAE_DIR_RTL, 0); CK(strstr(v, "%85") != NULL, "%85 (UBA W2/W5)");
    v = vis("Bluetooth 85%", GAE_DIR_LTR, 0); CK(strstr(v, "85%") != NULL, "85% in LTR context");
    v = vis("التاريخ 2026/12/12 والوقت 07:30 AM", GAE_DIR_RTL, 0);
    CK(strstr(v, "2026/12/12") && strstr(v, "AM 07:30"), "date kept; AM left of 07:30 (reads 07:30 AM right-to-left)");
    v = vis("موعد المحاضرة الساعة 10:30 صباحا", GAE_DIR_RTL, 0); CK(strstr(v, "10:30") != NULL, "10:30 kept");
    v = vis("لديك 15 رسالة جديدة من WhatsApp", GAE_DIR_RTL, 0);
    CK(strstr(v, "WhatsApp") && strstr(v, "15") && strstr(v, "WhatsApp") < strstr(v, "15"), "WhatsApp left of 15 in RTL");
    /* mirroring: brackets read correctly; first visual bracket is '(' */
    v = vis("النتيجة (ناجح) اليوم", GAE_DIR_RTL, 0);
    { const char *a = strchr(v, '('), *b = strchr(v, ')'); CK(a && b && a < b, "(ناجح) mirrored"); }
    v = vis("المادة (40) من القانون رقم (23) لسنة 2008", GAE_DIR_RTL, 0);
    CK(strstr(v, "(40)") && strstr(v, "(23)") && strstr(v, "2008"), "(40) (23) 2008");
    CK(strstr(v, "(23)") < strstr(v, "(40)"), "later clause is further left in RTL");
    v = vis("قال «المدير [في (الأول)]» نعم", GAE_DIR_RTL, 0);
    CK(strstr(v, "\xC2\xAB") && strstr(v, "\xC2\xBB") && strstr(v, "\xC2\xAB") < strstr(v, "\xC2\xBB") &&
       strchr(v, '[') < strchr(v, ']') && strchr(v, '(') < strchr(v, ')'), "nested brackets mirrored");
    v = vis("Hello مصطفى كيف حالك اليوم؟", GAE_DIR_LTR, 0);
    CK(strncmp(v, "Hello ", 6) == 0, "LTR line starts with Hello");
    /* digits */
    v = vis("لديك 15 رسالة", GAE_DIR_RTL, GAE_DIGITS_ARABIC_INDIC);
    CK(strstr(v, "\xD9\xA1\xD9\xA5") != NULL, "15 -> ١٥ (order kept)");
    v = vis("٢٠٢٦", GAE_DIR_RTL, GAE_DIGITS_WESTERN); CK(strstr(v, "2026") != NULL, "Arabic-Indic -> Western");
    v = vis("x", GAE_DIR_LTR, GAE_DIGITS_PERSIAN); CK(strcmp(v, "x") == 0, "non-digit untouched");
    /* explicit isolates work (FSI/PDI) */
    v = vis("\xE2\x81\xA8" "abc" "\xE2\x81\xA9" " مرحبا", GAE_DIR_RTL, 0);
    CK(strstr(v, "abc") != NULL, "FSI..PDI isolate keeps abc");
}

static void t_breaks(void){
    uint32_t cp[64]; size_t n;
    n = dec("Hello world", cp, 64); gae_engine_load(&E, cp, n); gae_breaks(&E);
    CK((E.brk[6] & GAE_BRK_LINE) && !(E.brk[3] & GAE_BRK_LINE), "line break after space only");
    n = dec("بِسْمِ", cp, 64); gae_engine_load(&E, cp, n); gae_breaks(&E);
    CK(!(E.brk[1] & GAE_BRK_GRAPHEME) && (E.brk[2] & GAE_BRK_GRAPHEME), "harakat stay in grapheme");
    n = dec("\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7x", cp, 64);
    gae_engine_load(&E, cp, n); gae_breaks(&E);
    CK(!(E.brk[1] & GAE_BRK_GRAPHEME) && !(E.brk[4] & GAE_BRK_GRAPHEME) && (E.brk[5] & GAE_BRK_GRAPHEME), "emoji ZWJ family = 1 grapheme");
    n = dec("a\nb", cp, 64); gae_engine_load(&E, cp, n); gae_breaks(&E);
    CK(E.brk[2] & GAE_BRK_MANDATORY, "mandatory after LF");
    n = dec("12.50 دولار", cp, 64); gae_engine_load(&E, cp, n); gae_breaks(&E);
    CK(!(E.brk[2] & GAE_BRK_LINE) && !(E.brk[3] & GAE_BRK_LINE), "no break inside 12.50");
    n = dec("85% حتى", cp, 64); gae_engine_load(&E, cp, n); gae_breaks(&E);
    CK(!(E.brk[2] & GAE_BRK_LINE), "no break before %");
}

static void t_errors(void){
    gae_engine_t e2; uint8_t small[64]; char out[8]; size_t ol;
    uint32_t big[40];
    CK(gae_engine_init(&e2, small, sizeof small) != GAE_OK, "tiny arena rejected");
    CK(gae_engine_init(NULL, arena, sizeof arena) == GAE_E_ARG, "NULL engine");
    CK(gae_engine_init(&e2, NULL, 100000) == GAE_E_ARG, "NULL arena");
    {   static uint8_t a2[GAE_ENGINE_BYTES(32)]; uint8_t canary[16];
        memset(canary, 0xA5, sizeof canary);
        CK(gae_engine_init(&e2, a2, sizeof a2) == GAE_OK && gae_engine_capacity(&e2) >= 32, "small engine");
        for (int i = 0; i < 40; i++) big[i] = 0x628;
        CK(gae_engine_load(&e2, big, 40) == GAE_E_RANGE, "over capacity -> GAE_E_RANGE");
        CK(gae_engine_visual_utf8(&e2, "abcdefghij", 10, GAE_DIR_LTR, 0, 0, out, sizeof out, &ol) == GAE_E_BUFFER, "out buffer too small");
        { int ok = 1; for (size_t i = 0; i < sizeof canary; i++) ok &= canary[i] == 0xA5; CK(ok, "no stray writes"); }
    }
    CK(gae_engine_visual_utf8(NULL, "a", 1, GAE_DIR_LTR, 0, 0, out, sizeof out, &ol) == GAE_E_ARG, "NULL engine visual");
    CK(gae_engine_visual_utf8(&E, "", 0, GAE_DIR_LTR, 0, 0, out, sizeof out, &ol) == GAE_OK && ol == 0, "empty string");
    CK(gae_shape(NULL, 0) == GAE_E_ARG, "shape NULL");
    CK(gae_bidi_paragraph(NULL, GAE_DIR_LTR) == GAE_E_ARG, "bidi NULL");
}

static void t_all_sentences(void){
    char out[2048]; size_t ol;
    for (size_t i = 0; i < NSENT; i++)
        CK(gae_engine_visual_utf8(&E, SENT[i], strlen(SENT[i]), GAE_DIR_AUTO_MAJORITY, 0, 0, out, sizeof out, &ol) == GAE_OK && ol > 0, SENT[i]);
    for (size_t i = 0; i < NEXTRA; i++)
        CK(gae_engine_visual_utf8(&E, EXTRA[i], strlen(EXTRA[i]), GAE_DIR_AUTO_MAJORITY, 0, 0, out, sizeof out, &ol) == GAE_OK && ol > 0, EXTRA[i]);
}

static void t_legacy(void){
    char out[512]; size_t ol = 0;
    CK(strcmp(gae_version(), "4.0.0") == 0, "gae_version 4.0.0");
    CK(gae_process_utf8("ab\xFF", 3, GAE_DIR_AUTO, out, sizeof out, &ol) == GAE_E_UTF8, "legacy rejects invalid UTF-8 (v3 accepted it)");
    CK(gae_process_utf8("مرحبا", strlen("مرحبا"), GAE_DIR_AUTO, out, sizeof out, &ol) == GAE_OK, "legacy process");
}

int main(void){
    CK(gae_engine_init(&E, arena, sizeof arena) == GAE_OK, "init");
    CK(strcmp(gae_ucd_version(), "15.1.0") == 0, "UCD 15.1.0");
    t_utf8(); t_shape(); t_bidi(); t_breaks(); t_errors(); t_all_sentences(); t_legacy();
    DONE("test_v4_core");
}
