#ifndef GAE_CTX_H
#define GAE_CTX_H
#include "gae.h"
/* Caller-owned work context: holds ALL scratch so the engine uses no large stack
 * frames and no static/global state. Allocate one per concurrent task (static,
 * pool, or stack) for thread-safety without the big call-path stack cost. */
typedef struct {
    uint32_t logical[GAE_MAX_CPS];
    uint32_t shaped[GAE_MAX_CPS];
    uint32_t visual[GAE_MAX_CPS];
    uint8_t  lvl[GAE_MAX_CPS];
    uint16_t cs[GAE_MAX_CPS], cl[GAE_MAX_CPS], ci[GAE_MAX_CPS];
    uint8_t  cv[GAE_MAX_CPS];
} gae_ctx_t;
int gae_shape_bidi_ctx (gae_ctx_t *ctx, const uint32_t *logical, size_t n, gae_dir_t base,
                        uint32_t *visual, size_t cap, size_t *out_len);
int gae_process_utf8_ctx(gae_ctx_t *ctx, const char *in, size_t in_len, gae_dir_t base,
                        char *out, size_t out_cap, size_t *out_len);
/* v4.0: options-driven pipeline (base dir + digit mapping) on a caller context. */
int gae_process_utf8_opts(gae_ctx_t *ctx, const char *in, size_t in_len, const gae_opts_t *opts,
                        char *out, size_t out_cap, size_t *out_len);
#endif
