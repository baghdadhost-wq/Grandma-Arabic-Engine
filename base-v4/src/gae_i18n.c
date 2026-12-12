/* Grandma Arabic Engine v4 - languages, strings, notifications, date/time. */
#include "gae_i18n.h"
#include <string.h>

static void copy_str(char *d, size_t cap, const char *s){
    if (!cap) return;
    gae_utf8_copy_sanitized(d, cap, s ? s : "", s ? strlen(s) : 0);
}

/* ---- languages ---- */
void gae_langreg_init(gae_langreg_t *r){ if (r) { memset(r, 0, sizeof *r); r->next_id = 1; } }

int gae_langreg_find(const gae_langreg_t *r, const char *code){
    if (!r || !code) return GAE_E_ARG;
    for (unsigned i = 0; i < r->count; i++) if (!strncmp(r->langs[i].code, code, sizeof r->langs[i].code)) return r->langs[i].id;
    return GAE_E_RANGE;
}

int gae_langreg_add(gae_langreg_t *r, const char *code, const char *name, gae_dir_t dir, int digits){
    int id;
    gae_language_t *l;
    if (!r || !code || !*code || strlen(code) >= sizeof r->langs[0].code) return GAE_E_ARG;
    if ((id = gae_langreg_find(r, code)) > 0) return id;            /* never replaced */
    if (r->count >= GAE_LANG_MAX) return GAE_E_RANGE;
    l = &r->langs[r->count];
    memset(l, 0, sizeof *l);
    l->id = r->next_id++;
    memcpy(l->code, code, strlen(code));
    copy_str(l->name, sizeof l->name, name ? name : code);
    l->dir = (uint8_t)dir; l->digits = (uint8_t)digits;
    r->count++;
    return l->id;
}

int gae_langreg_set_active(gae_langreg_t *r, uint16_t id){
    if (!r) return GAE_E_ARG;
    for (unsigned i = 0; i < r->count; i++) if (r->langs[i].id == id) { r->active = (uint8_t)i; return GAE_OK; }
    return GAE_E_RANGE;
}
const gae_language_t *gae_langreg_active(const gae_langreg_t *r){
    return (r && r->count) ? &r->langs[r->active] : NULL;
}
const gae_language_t *gae_langreg_get(const gae_langreg_t *r, unsigned i){
    return (r && i < r->count) ? &r->langs[i] : NULL;
}

uint32_t gae_crc32(const void *data, size_t n){
    const uint8_t *p = (const uint8_t *)data; uint32_t c = 0xFFFFFFFFu;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u))); }
    return ~c;
}

int gae_langreg_save(const gae_langreg_t *r, uint8_t *b, size_t cap, size_t *len){
    const gae_language_t *a = gae_langreg_active(r);
    uint32_t crc;
    if (!r || !b) return GAE_E_ARG;
    if (cap < GAE_LANG_BLOB_BYTES) return GAE_E_BUFFER;
    memset(b, 0, GAE_LANG_BLOB_BYTES);
    memcpy(b, "GAEL", 4); b[4] = 1; b[5] = a ? a->dir : 0; b[6] = a ? a->digits : 0; b[7] = r->count;
    if (a) memcpy(b + 8, a->code, 8);
    crc = gae_crc32(b, 20);
    b[20] = (uint8_t)crc; b[21] = (uint8_t)(crc >> 8); b[22] = (uint8_t)(crc >> 16); b[23] = (uint8_t)(crc >> 24);
    if (len) *len = GAE_LANG_BLOB_BYTES;
    return GAE_OK;
}

int gae_langreg_load(gae_langreg_t *r, const uint8_t *b, size_t len){
    char code[9]; uint32_t crc; int id;
    if (!r || !b) return GAE_E_ARG;
    if (len < GAE_LANG_BLOB_BYTES || memcmp(b, "GAEL", 4) || b[4] != 1) return GAE_E_STATE;
    crc = (uint32_t)b[20] | ((uint32_t)b[21] << 8) | ((uint32_t)b[22] << 16) | ((uint32_t)b[23] << 24);
    if (crc != gae_crc32(b, 20)) return GAE_E_STATE;
    memcpy(code, b + 8, 8); code[8] = 0;
    if ((id = gae_langreg_find(r, code)) <= 0) return GAE_E_RANGE;   /* saved language not built in */
    return gae_langreg_set_active(r, (uint16_t)id);
}

/* ---- strings ---- */
static const char *lookup(const gae_strtab_t *t, uint16_t id){
    size_t lo = 0, hi = t->n;
    while (lo < hi) {
        size_t m = (lo + hi) >> 1;
        if (t->s[m].id == id) return t->s[m].utf8;
        if (t->s[m].id < id) lo = m + 1; else hi = m;
    }
    return NULL;
}
const char *gae_str(const gae_strtab_t *tabs, unsigned n, const char *lang, const char *fb, uint16_t id){
    const char *s;
    for (int pass = 0; pass < 2; pass++) {
        const char *want = pass ? fb : lang;
        if (!want) continue;
        for (unsigned i = 0; i < n; i++)
            if (tabs[i].lang && !strcmp(tabs[i].lang, want) && (s = lookup(&tabs[i], id)) != NULL) return s;
    }
    return NULL;
}

/* ---- UTF-8 sanitising copy ---- */
int gae_utf8_copy_sanitized(char *dst, size_t cap, const char *src, size_t n){
    size_t i = 0, o = 0; int trunc = 0;
    if (!dst || !cap) return 1;
    while (i < n && src[i]) {
        uint32_t cp; char tmp[4]; size_t w;
        int k = gae_utf8_next(src + i, n - i, &cp);
        size_t used = (k > 0) ? (size_t)k : (size_t)(k < 0 ? -k : 1);
        if (k <= 0) cp = 0xFFFDu;
        if (cp < 0x20u && cp != 0x0Au && cp != 0x09u) cp = 0x20u;   /* control chars -> space */
        w = gae_utf8_put(cp, tmp, sizeof tmp);
        if (o + w + 1 > cap) { trunc = 1; break; }
        memcpy(dst + o, tmp, w); o += w; i += used;
    }
    dst[o] = 0;
    return trunc;
}

/* ---- notifications ---- */
void gae_notifq_init(gae_notifq_t *q){ if (q) { memset(q, 0, sizeof *q); q->next_id = 1; } }

uint32_t gae_notifq_push(gae_notifq_t *q, const char *app, const char *title, const char *body, uint32_t time){
    gae_notif_t *nf; unsigned slot; int t = 0;
    uint32_t cps[96]; size_t nc = 0, nt = 0;
    if (!q) return 0;
    if (q->count == GAE_NOTIF_MAX) { q->head = (uint8_t)((q->head + 1) % GAE_NOTIF_MAX); q->count--; q->dropped++; }
    slot = (q->head + q->count) % GAE_NOTIF_MAX;
    nf = &q->q[slot];
    memset(nf, 0, sizeof *nf);
    nf->id = q->next_id++; nf->time = time;
    t |= gae_utf8_copy_sanitized(nf->app, sizeof nf->app, app ? app : "", app ? strlen(app) : 0);
    t |= gae_utf8_copy_sanitized(nf->title, sizeof nf->title, title ? title : "", title ? strlen(title) : 0);
    t |= gae_utf8_copy_sanitized(nf->body, sizeof nf->body, body ? body : "", body ? strlen(body) : 0);
    nf->truncated = (uint8_t)t;
    /* direction from the first 96 code points of title+body */
    gae_utf8_decode_lossy(nf->title, strlen(nf->title), cps, 48, &nc);
    gae_utf8_decode_lossy(nf->body, strlen(nf->body), cps + nc, 96 - nc, &nt);
    if (nt == 0 && nc == 0) nf->dir = GAE_DIR_LTR;
    else nf->dir = (uint8_t)gae_detect_dir(cps, nc + nt, 1);
    q->count++;
    return nf->id;
}

const gae_notif_t *gae_notifq_get(const gae_notifq_t *q, unsigned i){
    if (!q || i >= q->count) return NULL;
    return &q->q[(q->head + q->count - 1u - i) % GAE_NOTIF_MAX];
}

int gae_notifq_remove(gae_notifq_t *q, uint32_t id){
    unsigned i, k;
    if (!q) return GAE_E_ARG;
    for (i = 0; i < q->count; i++) if (q->q[(q->head + i) % GAE_NOTIF_MAX].id == id) break;
    if (i == q->count) return GAE_E_RANGE;
    for (k = i; k + 1 < q->count; k++)
        q->q[(q->head + k) % GAE_NOTIF_MAX] = q->q[(q->head + k + 1) % GAE_NOTIF_MAX];
    q->count--;
    return GAE_OK;
}

/* ---- date / time ---- */
static const char *const MONTH_IQ[12] = { "كانون الثاني", "شباط", "آذار", "نيسان", "أيار", "حزيران",
    "تموز", "آب", "أيلول", "تشرين الأول", "تشرين الثاني", "كانون الأول" };
static const char *const MONTH_MSA[12] = { "يناير", "فبراير", "مارس", "أبريل", "مايو", "يونيو",
    "يوليو", "أغسطس", "سبتمبر", "أكتوبر", "نوفمبر", "ديسمبر" };
static const char *const MONTH_EN[12] = { "January", "February", "March", "April", "May", "June", "July",
    "August", "September", "October", "November", "December" };
static const char *const DAY_AR[7] = { "الأحد", "الاثنين", "الثلاثاء", "الأربعاء", "الخميس", "الجمعة", "السبت" };
static const char *const DAY_EN[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };

typedef struct { char *p; size_t cap, o; int err; } sb_t;
static void sb_s(sb_t *b, const char *s){
    size_t n = strlen(s);
    if (b->err || b->o + n + 1 > b->cap) { b->err = 1; return; }
    memcpy(b->p + b->o, s, n); b->o += n; b->p[b->o] = 0;
}
static void sb_num(sb_t *b, int v, int width, int digits){
    char t[12]; int n = 0, neg = v < 0; unsigned u = neg ? (unsigned)(-(long)v) : (unsigned)v;
    do { t[n++] = (char)('0' + u % 10u); u /= 10u; } while (u && n < 11);
    while (n < width && n < 11) t[n++] = '0';
    if (neg) sb_s(b, "-");
    while (n--) {
        char d[4]; uint32_t cp = (uint32_t)t[n];
        if (digits == GAE_DIGITS_ARABIC_INDIC) cp = 0x0660u + (cp - '0');
        else if (digits == GAE_DIGITS_PERSIAN) cp = 0x06F0u + (cp - '0');
        d[gae_utf8_put(cp, d, 3)] = 0;
        sb_s(b, d);
    }
}

int gae_weekday(int y, int m, int d){
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[(m - 1) % 12] + d) % 7;
}

int gae_fmt_time(char *out, size_t cap, int h, int mi, unsigned fl, int digits){
    sb_t b; int en = (fl & GAE_FMT_EN) != 0;
    if (!out || !cap) return GAE_E_ARG;
    if (h < 0 || h > 23 || mi < 0 || mi > 59) return GAE_E_RANGE;
    b.p = out; b.cap = cap; b.o = 0; b.err = 0; out[0] = 0;
    if (fl & GAE_FMT_24H) { sb_num(&b, h, 2, digits); sb_s(&b, ":"); sb_num(&b, mi, 2, digits); }
    else {
        int h12 = h % 12 == 0 ? 12 : h % 12;
        sb_num(&b, h12, 2, digits); sb_s(&b, ":"); sb_num(&b, mi, 2, digits); sb_s(&b, " ");
        sb_s(&b, en ? (h < 12 ? "AM" : "PM") : (h < 12 ? "صباحا" : "مساء"));
    }
    return b.err ? GAE_E_BUFFER : (int)b.o;
}

int gae_fmt_date(char *out, size_t cap, int y, int m, int d, unsigned fl, int digits){
    sb_t b; int en = (fl & GAE_FMT_EN) != 0;
    static const int mdays[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (!out || !cap) return GAE_E_ARG;
    if (y < 1 || y > 9999 || m < 1 || m > 12 || d < 1 || d > mdays[m - 1]) return GAE_E_RANGE;
    if (m == 2 && d == 29 && !((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return GAE_E_RANGE;
    b.p = out; b.cap = cap; b.o = 0; b.err = 0; out[0] = 0;
    if (fl & GAE_FMT_WEEKDAY) { sb_s(&b, (en ? DAY_EN : DAY_AR)[gae_weekday(y, m, d)]); sb_s(&b, en ? ", " : "، "); }
    if (en) { sb_s(&b, MONTH_EN[m - 1]); sb_s(&b, " "); sb_num(&b, d, 1, digits); sb_s(&b, ", "); sb_num(&b, y, 4, digits); }
    else {
        sb_num(&b, d, 1, digits); sb_s(&b, " ");
        sb_s(&b, (fl & GAE_FMT_AR_MSA) ? MONTH_MSA[m - 1] : MONTH_IQ[m - 1]);
        sb_s(&b, " "); sb_num(&b, y, 4, digits);
    }
    return b.err ? GAE_E_BUFFER : (int)b.o;
}
