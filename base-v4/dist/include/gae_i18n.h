/* Grandma Arabic Engine v4 - languages, UI strings, notifications, date/time.
 * Every object is caller-owned (no globals, no heap): put one per task/thread
 * or guard a shared one with your RTOS mutex. Arabic is ADDED to the registry;
 * it never replaces an existing language. */
#ifndef GAE_I18N_H
#define GAE_I18N_H
#include "gae_engine.h"
#ifdef __cplusplus
extern "C" {
#endif

/* ----------------------------------------------------------- languages */
#ifndef GAE_LANG_MAX
#define GAE_LANG_MAX 8
#endif
typedef struct {
    uint16_t id;
    char     code[8];        /* BCP-47 style: "en", "ar", "ar-IQ" */
    char     name[32];       /* native name, UTF-8 */
    uint8_t  dir;            /* gae_dir_t of UI text */
    uint8_t  digits;         /* preferred GAE_DIGITS_* for this language */
} gae_language_t;
typedef struct {
    gae_language_t langs[GAE_LANG_MAX];
    uint8_t  count, active;  /* active = index into langs */
    uint16_t next_id;
} gae_langreg_t;

void gae_langreg_init(gae_langreg_t *r);
/* Adds a language; an existing code returns its id unchanged (never replaced). */
int  gae_langreg_add(gae_langreg_t *r, const char *code, const char *name, gae_dir_t dir, int digits);
int  gae_langreg_find(const gae_langreg_t *r, const char *code);          /* id or GAE_E_RANGE */
int  gae_langreg_set_active(gae_langreg_t *r, uint16_t id);
const gae_language_t *gae_langreg_active(const gae_langreg_t *r);
const gae_language_t *gae_langreg_get(const gae_langreg_t *r, unsigned index);
/* Persistence blob (for a flash KV / settings page): magic "GAEL", version,
 * active language code, CRC-32. 24 bytes. A corrupt or foreign blob is
 * rejected with GAE_E_STATE and the registry is left unchanged. */
#define GAE_LANG_BLOB_BYTES 24u
int  gae_langreg_save(const gae_langreg_t *r, uint8_t *blob, size_t cap, size_t *len);
int  gae_langreg_load(gae_langreg_t *r, const uint8_t *blob, size_t len);
uint32_t gae_crc32(const void *data, size_t n);

/* ------------------------------------------------------------- strings */
typedef struct { uint16_t id; const char *utf8; } gae_str_t;
typedef struct { const char *lang; const gae_str_t *s; uint16_t n; } gae_strtab_t;   /* s sorted by id */
/* String for `id` in language `lang`, else in `fallback`, else NULL. */
const char *gae_str(const gae_strtab_t *tabs, unsigned ntabs, const char *lang, const char *fallback, uint16_t id);

/* ------------------------------------------------------- notifications */
#ifndef GAE_NOTIF_MAX
#define GAE_NOTIF_MAX 8
#endif
#define GAE_NOTIF_APP   24
#define GAE_NOTIF_TITLE 64
#define GAE_NOTIF_BODY  256
typedef struct {
    uint32_t id, time;
    char app[GAE_NOTIF_APP], title[GAE_NOTIF_TITLE], body[GAE_NOTIF_BODY];
    uint8_t dir;             /* direction detected from title+body (HL1 majority) */
    uint8_t truncated;       /* 1 if any field had to be cut (on a UTF-8 boundary) */
} gae_notif_t;
typedef struct { gae_notif_t q[GAE_NOTIF_MAX]; uint8_t head, count; uint32_t next_id, dropped; } gae_notifq_t;
void gae_notifq_init(gae_notifq_t *q);
/* Copies the strings (invalid UTF-8 -> U+FFFD). When full, the oldest is
 * dropped (counted in q->dropped). Returns the new id. */
uint32_t gae_notifq_push(gae_notifq_t *q, const char *app, const char *title, const char *body, uint32_t time);
const gae_notif_t *gae_notifq_get(const gae_notifq_t *q, unsigned i);    /* 0 = newest */
int gae_notifq_remove(gae_notifq_t *q, uint32_t id);
/* Sanitising copy: lossy UTF-8 into dst (cap bytes incl. NUL), never splits a
 * sequence. Returns 1 if truncated. */
int gae_utf8_copy_sanitized(char *dst, size_t cap, const char *src, size_t src_len);

/* ---------------------------------------------------------- date/time */
#define GAE_FMT_AR_IQ  0x01u   /* Levantine/Iraqi month names (كانون الثاني ...) */
#define GAE_FMT_AR_MSA 0x02u   /* Egyptian/Gulf names (يناير ...) */
#define GAE_FMT_EN     0x04u
#define GAE_FMT_24H    0x10u
#define GAE_FMT_WEEKDAY 0x20u
int gae_fmt_time(char *out, size_t cap, int hour, int minute, unsigned flags, int digits);
int gae_fmt_date(char *out, size_t cap, int year, int month, int day, unsigned flags, int digits);
int gae_weekday(int year, int month, int day);    /* 0 = Sunday */

#ifdef __cplusplus
}
#endif
#endif
