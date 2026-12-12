/* Runs the official Unicode LineBreakTest.txt, GraphemeBreakTest.txt and
 * WordBreakTest.txt against the engine's UAX #14 / UAX #29 code. */
#include "../../src/gae_unicode.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXN = 2048 };
static uint32_t cp[MAXN]; static uint8_t brk[MAXN], sc[MAXN], expect[MAXN + 1];

static int parse(char *line, size_t *n){
    char *p = line; *n = 0;
    while (*p && *p != '#') {
        if ((unsigned char)p[0] == 0xC3 && (unsigned char)p[1] == 0xB7) { expect[*n] = 1; p += 2; continue; } /* ÷ */
        if ((unsigned char)p[0] == 0xC3 && (unsigned char)p[1] == 0x97) { expect[*n] = 0; p += 2; continue; } /* × */
        if ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'F')) {
            if (*n >= MAXN) return 0;
            cp[(*n)++] = (uint32_t)strtoul(p, &p, 16); continue;
        }
        p++;
    }
    return *n > 0;
}

static int run(const char *path, int kind, long *pass, long *fail){
    FILE *f = fopen(path, "r"); static char line[1 << 17]; int shown = 0;
    uint8_t flag = kind == 0 ? GAE_BRK_LINE : kind == 1 ? GAE_BRK_GRAPHEME : GAE_BRK_WORD;
    if (!f) { perror(path); return -1; }
    while (fgets(line, sizeof line, f)) {
        size_t n, i; int ok = 1;
        if (line[0] == '#' || !parse(line, &n)) continue;
        memset(brk, 0, n);
        if (kind == 0) gae_uax14_breaks(cp, n, brk, sc);
        else if (kind == 1) gae_uax29_graphemes(cp, n, brk);
        else gae_uax29_words(cp, n, brk, sc);
        for (i = 1; i < n; i++) if (((brk[i] & flag) != 0) != expect[i]) { ok = 0; break; }
        if (ok) (*pass)++;
        else { (*fail)++; if (shown++ < 12) printf("[%d] mismatch at %zu: %s", kind, i, line); }
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv){
    long p[3] = {0}, fl[3] = {0}; const char *nm[3] = {"LineBreakTest.txt    ", "GraphemeBreakTest.txt", "WordBreakTest.txt    "};
    if (argc < 4) { fprintf(stderr, "usage: %s LineBreakTest GraphemeBreakTest WordBreakTest\n", argv[0]); return 2; }
    for (int k = 0; k < 3; k++) if (run(argv[k + 1], k, &p[k], &fl[k])) return 2;
    for (int k = 0; k < 3; k++) printf("%s : %ld passed, %ld failed\n", nm[k], p[k], fl[k]);
    return (fl[0] || fl[1] || fl[2]) ? 1 : 0;
}
