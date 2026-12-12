/* Grandma Arabic Engine v4 - v3 API compatibility layer on top of the v4 core.
 * Behavioural changes vs v3 (documented in CHANGELOG.md):
 *  - full UAX #9 instead of the v3 subset (results now match the Unicode tests);
 *  - strict UTF-8 (invalid input -> GAE_E_UTF8 instead of garbage);
 *  - non-ctx calls use a GAE_LEGACY_STACK_CPS engine on the stack (~4.5 KB at
 *    256) instead of ~10 KB; longer input -> GAE_E_RANGE (use the _ctx API). */
#include "gae.h"
#include "gae_ctx.h"
#include "gae_unicode.h"

const char *gae_version(void){ return GAE_VERSION_STR; }

typedef struct { uint32_t *out; size_t cap, o; } sink32_t;
static int put32(void *u, uint32_t g){
    sink32_t *k = (sink32_t *)u;
    if (k->o >= k->cap) return GAE_E_BUFFER;
    k->out[k->o++] = g;
    return GAE_OK;
}
static int is_para_sep(uint32_t c){
    return c == 0x0Au || c == 0x0Du || c == 0x1Cu || c == 0x1Du || c == 0x1Eu || c == 0x85u || c == 0x2029u;
}

/* logical UTF-32 -> visual UTF-32, paragraph by paragraph, separators kept */
static int visual32(gae_engine_t *e, const uint32_t *in, size_t n, gae_dir_t base,
                    uint32_t *out, size_t cap, size_t *out_len){
    sink32_t k; size_t i = 0;
    k.out = out; k.cap = cap; k.o = 0;
    if (out_len) *out_len = 0;
    if ((!in && n) || (!out && cap)) return GAE_E_ARG;
    while (i < n) {
        size_t j = i, r;
        while (j < n && !is_para_sep(in[j])) j++;
        if ((r = (size_t)gae_engine_load(e, in + i, j - i)) != GAE_OK) return (int)r;
        gae_shape(e, 0);
        gae_bidi_paragraph(e, base);
        if ((r = (size_t)gae_engine_emit_line(e, 0, e->n, GAE_DIGITS_KEEP, put32, &k)) != GAE_OK) return (int)r;
        if (j < n) { if (put32(&k, in[j]) != GAE_OK) return GAE_E_BUFFER; j++; }
        i = j;
    }
    if (out_len) *out_len = k.o;
    return GAE_OK;
}

int gae_shape_bidi_ctx(gae_ctx_t *ctx, const uint32_t *logical, size_t n, gae_dir_t base,
                       uint32_t *visual, size_t cap, size_t *out_len){
    if (!ctx) return GAE_E_ARG;
    if (gae_engine_init(&ctx->e, ctx->arena.b, sizeof ctx->arena.b) != GAE_OK) return GAE_E_ARG;
    return visual32(&ctx->e, logical, n, base, visual, cap, out_len);
}

int gae_process_utf8_ctx(gae_ctx_t *ctx, const char *in, size_t in_len, gae_dir_t base,
                         char *out, size_t out_cap, size_t *out_len){
    if (!ctx) return GAE_E_ARG;
    if (gae_engine_init(&ctx->e, ctx->arena.b, sizeof ctx->arena.b) != GAE_OK) return GAE_E_ARG;
    return gae_engine_visual_utf8(&ctx->e, in, in_len, base, 0, GAE_DIGITS_KEEP, out, out_cap, out_len);
}

int gae_shape_bidi(const uint32_t *logical, size_t n, gae_dir_t base, uint32_t *visual, size_t cap, size_t *out_len){
    union { uint64_t a; uint8_t b[GAE_ENGINE_BYTES(GAE_LEGACY_STACK_CPS)]; } arena;
    gae_engine_t e;
    if (gae_engine_init(&e, arena.b, sizeof arena.b) != GAE_OK) return GAE_E_ARG;
    return visual32(&e, logical, n, base, visual, cap, out_len);
}

int gae_process_utf8(const char *in, size_t in_len, gae_dir_t base, char *out, size_t out_cap, size_t *out_len){
    union { uint64_t a; uint8_t b[GAE_ENGINE_BYTES(GAE_LEGACY_STACK_CPS)]; } arena;
    gae_engine_t e;
    if (gae_engine_init(&e, arena.b, sizeof arena.b) != GAE_OK) return GAE_E_ARG;
    return gae_engine_visual_utf8(&e, in, in_len, base, 0, GAE_DIGITS_KEEP, out, out_cap, out_len);
}

int gae_is_arabic(uint32_t cp){
    return (cp >= 0x0600u && cp <= 0x06FFu) || (cp >= 0x0750u && cp <= 0x077Fu) || (cp >= 0x08A0u && cp <= 0x08FFu) ||
           (cp >= 0xFB50u && cp <= 0xFDFFu) || (cp >= 0xFE70u && cp <= 0xFEFFu);
}
int gae_is_transparent(uint32_t cp){ return gae_ucd_joining_type(cp) == GAE_JT_T; }

uint32_t gae_shape_form(uint32_t base, int jp, int jn){
    uint32_t f = 0;
    if (jp && jn) f = gae_ucd_form(base, 3);
    if (!f && jn) f = gae_ucd_form(base, 2);
    if (!f && jp) f = gae_ucd_form(base, 1);
    if (!f) f = gae_ucd_form(base, 0);
    return f ? f : base;
}

/* DEPRECATED column wrapping kept from v3 (unchanged semantics). */
int gae_wrap(const uint32_t *logical, size_t n, size_t max_cols, size_t *starts, size_t cap){
    size_t nl = 0, col = 0, line_start = 0, last_break = (size_t)-1;
    if (!logical || !starts || max_cols == 0) return GAE_E_ARG;
    if (cap == 0) return GAE_E_BUFFER;
    starts[nl++] = 0;
    for (size_t i = 0; i < n; i++) {
        uint32_t cp = logical[i];
        size_t w = gae_is_transparent(cp) ? 0 : 1;
        if (cp == 0x20u) last_break = i;
        if (col + w > max_cols) {
            size_t brk = (last_break != (size_t)-1 && last_break > line_start) ? last_break + 1 : i;
            if (nl >= cap) return GAE_E_BUFFER;
            starts[nl++] = brk; line_start = brk; last_break = (size_t)-1;
            col = 0;
            for (size_t k = brk; k <= i; k++) if (!gae_is_transparent(logical[k])) col++;
        } else col += w;
    }
    return (int)nl;
}
