#ifndef GAE_LANG_H
#define GAE_LANG_H
#include "gae.h"
#define GAE_MAX_LANGS 8
typedef struct { uint16_t id; char code[8]; char name[32]; gae_dir_t dir; } gae_lang_t;
/* Registration keeps every language; Arabic is added, never replaces one. */
int  gae_lang_register(const char *code, const char *name, gae_dir_t dir); /* ->id or <0 */
int  gae_lang_count(void);
const gae_lang_t *gae_lang_get(int index);
int  gae_lang_find(const char *code);           /* ->id or GAE_E_RANGE */
int  gae_lang_set_active(uint16_t id);          /* ->GAE_OK / error */
const gae_lang_t *gae_lang_active(void);
void gae_lang_reset(void);                      /* for tests */
/* persistence to a fixed blob (simulated flash KV, no filesystem needed) */
int  gae_lang_save(uint8_t *blob, size_t cap, size_t *len);
int  gae_lang_load(const uint8_t *blob, size_t len);
#endif
