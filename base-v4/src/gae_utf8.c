/* UTF-8 <-> UTF-32 per Unicode 15.1 Table 3-7 (well-formed byte sequences).
 * Lossy mode follows the "maximal subpart" practice (U+FFFD per subpart). */
#include "gae_engine.h"

/* Decode one sequence at s[0..n). Returns the byte length (>0) with *cp set,
 * or -k where k>=1 is the length of the maximal invalid subpart. */
static int dec1(const unsigned char *s, size_t n, uint32_t *cp){
    unsigned c = s[0];
    unsigned lo = 0x80, hi = 0xBF;
    int need; uint32_t v;
    if (c < 0x80u) { *cp = c; return 1; }
    if (c >= 0xC2u && c <= 0xDFu) { need = 1; v = c & 0x1Fu; }
    else if (c >= 0xE0u && c <= 0xEFu) { need = 2; v = c & 0x0Fu;
        if (c == 0xE0u) lo = 0xA0; else if (c == 0xEDu) hi = 0x9F; }
    else if (c >= 0xF0u && c <= 0xF4u) { need = 3; v = c & 0x07u;
        if (c == 0xF0u) lo = 0x90; else if (c == 0xF4u) hi = 0x8F; }
    else return -1;
    for (int k = 1; k <= need; k++) {
        if ((size_t)k >= n) return -k;
        unsigned b = s[k];
        if (b < lo || b > hi) return -k;
        lo = 0x80; hi = 0xBF;
        v = (v << 6) | (b & 0x3Fu);
    }
    *cp = v;
    return need + 1;
}

int gae_utf8_decode_strict(const char *in, size_t n, uint32_t *out, size_t cap,
                           size_t *outn, size_t *err_off){
    size_t i = 0, o = 0;
    const unsigned char *s = (const unsigned char *)in;
    if (outn) *outn = 0;
    if (!in && n) return GAE_E_ARG;
    while (i < n) {
        uint32_t cp; int k = dec1(s + i, n - i, &cp);
        if (k < 0) { if (outn) *outn = o; if (err_off) *err_off = i; return GAE_E_UTF8; }
        if (o >= cap) { if (outn) *outn = o; return GAE_E_BUFFER; }
        if (out) out[o] = cp;
        o++; i += (size_t)k;
    }
    if (outn) *outn = o;
    return GAE_OK;
}

int gae_utf8_decode_lossy(const char *in, size_t n, uint32_t *out, size_t cap, size_t *outn){
    size_t i = 0, o = 0;
    const unsigned char *s = (const unsigned char *)in;
    if (outn) *outn = 0;
    if (!in && n) return GAE_E_ARG;
    while (i < n) {
        uint32_t cp; int k = dec1(s + i, n - i, &cp);
        if (k < 0) { cp = 0xFFFDu; k = -k; }
        if (o >= cap) { if (outn) *outn = o; return GAE_E_BUFFER; }
        if (out) out[o] = cp;
        o++; i += (size_t)k;
    }
    if (outn) *outn = o;
    return GAE_OK;
}

size_t gae_utf8_put(uint32_t cp, char *out, size_t cap){
    if ((cp >= 0xD800u && cp <= 0xDFFFu) || cp > 0x10FFFFu) return 0;
    if (cp < 0x80u) { if (cap < 1) return 0; out[0] = (char)cp; return 1; }
    if (cp < 0x800u) { if (cap < 2) return 0;
        out[0] = (char)(0xC0u | (cp >> 6)); out[1] = (char)(0x80u | (cp & 0x3Fu)); return 2; }
    if (cp < 0x10000u) { if (cap < 3) return 0;
        out[0] = (char)(0xE0u | (cp >> 12)); out[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        out[2] = (char)(0x80u | (cp & 0x3Fu)); return 3; }
    if (cap < 4) return 0;
    out[0] = (char)(0xF0u | (cp >> 18)); out[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
    out[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu)); out[3] = (char)(0x80u | (cp & 0x3Fu));
    return 4;
}

/* ---- v3-compatible entry points (now strict) ---- */
int gae_utf8_decode(const char *in, size_t n, uint32_t *out, size_t cap, size_t *outn){
    return gae_utf8_decode_strict(in, n, out, cap, outn, 0);
}
int gae_utf32_encode(const uint32_t *in, size_t n, char *out, size_t cap, size_t *outn){
    size_t o = 0;
    if (outn) *outn = 0;
    for (size_t i = 0; i < n; i++) {
        size_t k;
        if ((in[i] >= 0xD800u && in[i] <= 0xDFFFu) || in[i] > 0x10FFFFu) return GAE_E_UTF8;
        k = gae_utf8_put(in[i], out + o, cap - o);
        if (!k) return GAE_E_BUFFER;
        o += k;
    }
    if (outn) *outn = o;
    return GAE_OK;
}

/* Internal: decode one code point; returns byte length (>0) or -k (invalid). */
int gae_utf8_next(const char *in, size_t n, uint32_t *cp){
    if (!n) return 0;
    return dec1((const unsigned char *)in, n, cp);
}
