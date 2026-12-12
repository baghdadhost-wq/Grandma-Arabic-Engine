#ifndef GAE_RESOURCE_H
#define GAE_RESOURCE_H
#include "gae.h"
typedef struct { uint16_t id; uint16_t lang_id; const char *utf8; } gae_string_t;
#define GAE_MAX_STRINGS 64
void gae_res_reset(void);
int  gae_res_add(uint16_t id, uint16_t lang_id, const char *utf8);
/* lookup for active-or-given language; falls back to default_lang if missing. */
const char *gae_res_get(uint16_t id, uint16_t lang_id, uint16_t default_lang);
int  gae_res_count(void);
#endif
