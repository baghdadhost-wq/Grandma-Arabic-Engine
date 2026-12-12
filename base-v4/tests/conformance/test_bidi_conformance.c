#define _DEFAULT_SOURCE 1  /* strsep */
/* Runs the official Unicode BidiTest.txt and BidiCharacterTest.txt against the
 * engine (UAX #9 incl. L1/L2). Usage: test_bidi_conformance BidiTest.txt BidiCharacterTest.txt */
#include "../../src/gae_unicode.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *BCN[] = {"L","R","AL","EN","ES","ET","AN","CS","NSM","BN","B","S","WS","ON",
  "LRE","LRO","RLE","RLO","PDF","LRI","RLI","FSI","PDI"};
static int bc_from(const char *s){ for (int i = 0; i < GAE_BC_COUNT; i++) if (!strcmp(s, BCN[i])) return i; return -1; }

static uint8_t arena[GAE_ENGINE_BYTES(512)];
static gae_engine_t E;
static uint16_t order[512];

static int parse_levels(char *s, int *lv, int max){
    int n = 0; char *t = strtok(s, " \t");
    while (t && n < max) { lv[n++] = (t[0] == 'x') ? -1 : atoi(t); t = strtok(NULL, " \t"); }
    return n;
}
static int check(size_t n, const int *exp_lv, const int *exp_ord, int nord, int verbose, const char *line){
    size_t m;
    gae_bidi_line_l1(&E, 0, n);
    for (size_t i = 0; i < n; i++) {
        int got = (E.lvl[i] == 0xFF) ? -1 : E.lvl[i];
        if (got != exp_lv[i]) { if (verbose) printf("LEVEL MISMATCH @%zu got %d exp %d : %s\n", i, got, exp_lv[i], line); return 0; }
    }
    m = gae_bidi_line_order(&E, 0, n, order);
    if ((int)m != nord) { if (verbose) printf("ORDER COUNT %zu vs %d : %s\n", m, nord, line); return 0; }
    for (size_t k = 0; k < m; k++) if (order[k] != exp_ord[k]) { if (verbose) printf("ORDER MISMATCH : %s\n", line); return 0; }
    return 1;
}

static int run_biditest(const char *path, long *pass, long *fail){
    FILE *f = fopen(path, "r"); static char line[4096]; static int lv[512], ord[512]; int nlv = 0, nord = 0; int shown = 0;  /* static: harness buffers stay off the 16 KB target stack */
    if (!f) { perror(path); return -1; }
    while (fgets(line, sizeof line, f)) {
        char copy[4096], *semi, *p; int bits; size_t n = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0] || line[0] == '#') continue;
        if (!strncmp(line, "@Levels:", 8)) { static char t[4096]; strcpy(t, line + 8); nlv = parse_levels(t, lv, 512); continue; }
        if (!strncmp(line, "@Reorder:", 9)) { static char t[4096]; strcpy(t, line + 9); nord = parse_levels(t, ord, 512); continue; }
        if (line[0] == '@') continue;
        strcpy(copy, line);
        semi = strchr(copy, ';'); if (!semi) continue;
        *semi = 0; bits = atoi(semi + 1);
        for (p = strtok(copy, " "); p; p = strtok(NULL, " ")) E.ocls[n++] = (uint8_t)bc_from(p);
        if ((int)n != nlv) { printf("bad line %s\n", line); continue; }
        for (int b = 0; b < 3; b++) {
            int pl = (b == 0) ? -1 : (b == 1 ? 0 : 1);
            if (!(bits & (1 << b))) continue;
            gae_bidi_resolve(&E, n, pl, 0);
            if (check(n, lv, ord, nord, shown < 15, line)) (*pass)++; else { (*fail)++; shown++; }
        }
    }
    fclose(f);
    return 0;
}

static int run_chartest(const char *path, long *pass, long *fail){
    FILE *f = fopen(path, "r"); static char line[8192]; int shown = 0;
    if (!f) { perror(path); return -1; }
    while (fgets(line, sizeof line, f)) {
        char *fld[5], *p = line, *t; int nf = 0, lv[512], ord[512], nlv, nord, dir, rpl; size_t n = 0;
        static char orig[8192];
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0] || line[0] == '#') continue;
        strcpy(orig, line);
        while (nf < 5 && (t = strsep(&p, ";")) != NULL) fld[nf++] = t;
        if (nf < 5) continue;
        for (t = strtok(fld[0], " "); t; t = strtok(NULL, " ")) E.cp[n++] = (uint32_t)strtoul(t, NULL, 16);
        dir = atoi(fld[1]); rpl = atoi(fld[2]);
        nlv = parse_levels(fld[3], lv, 512); nord = parse_levels(fld[4], ord, 512);
        if ((size_t)nlv != n) continue;
        E.n = n;
        gae_bidi_paragraph(&E, dir == 2 ? GAE_DIR_AUTO : (dir == 1 ? GAE_DIR_RTL : GAE_DIR_LTR));
        if (E.para_level != rpl) { (*fail)++; if (shown++ < 15) printf("PARA LEVEL %d vs %d : %s\n", E.para_level, rpl, orig); continue; }
        if (check(n, lv, ord, nord, shown < 15, orig)) (*pass)++; else { (*fail)++; shown++; }
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv){
    long p1 = 0, f1 = 0, p2 = 0, f2 = 0;
    if (argc < 3) { fprintf(stderr, "usage: %s BidiTest.txt BidiCharacterTest.txt\n", argv[0]); return 2; }
    if (gae_engine_init(&E, arena, sizeof arena) != GAE_OK) return 2;
    if (run_biditest(argv[1], &p1, &f1) || run_chartest(argv[2], &p2, &f2)) return 2;
    printf("BidiTest.txt          : %ld passed, %ld failed\n", p1, f1);
    printf("BidiCharacterTest.txt : %ld passed, %ld failed\n", p2, f2);
    printf("UCD version %s\n", gae_ucd_version());
    return (f1 || f2) ? 1 : 0;
}
