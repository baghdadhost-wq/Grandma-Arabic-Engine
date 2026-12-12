#ifndef GAE_CTX_H
#define GAE_CTX_H
#include "gae.h"
/* Caller-owned work context for the v3-compatible _ctx wrappers. In v4 it is
 * just an engine plus its arena for GAE_MAX_CPS code points:
 * GAE_ENGINE_BYTES(512) = 8072 B (v3: 10240 B). No static/global state. */
typedef struct {
    gae_engine_t e;
    union { uint64_t align; uint8_t b[GAE_ENGINE_BYTES(GAE_MAX_CPS)]; } arena;
} gae_ctx_t;
int gae_shape_bidi_ctx (gae_ctx_t *ctx, const uint32_t *logical, size_t n, gae_dir_t base,
                        uint32_t *visual, size_t cap, size_t *out_len);
int gae_process_utf8_ctx(gae_ctx_t *ctx, const char *in, size_t in_len, gae_dir_t base,
                        char *out, size_t out_cap, size_t *out_len);
#endif
