#ifndef GAE_TCHECK_H
#define GAE_TCHECK_H
#include <stdio.h>
static int t_fail, t_pass;
#define CK(c, msg) do { if (c) t_pass++; else { t_fail++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, msg); } } while (0)
#define DONE(name) do { printf("%s: %d passed, %d failed\n", name, t_pass, t_fail); return t_fail ? 1 : 0; } while (0)
#endif
