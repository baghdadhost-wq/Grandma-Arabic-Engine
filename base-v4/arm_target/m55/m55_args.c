#undef main
/* main() for programs that take arguments: reads the command line from the
 * host through semihosting SYS_GET_CMDLINE (QEMU: -append "...") and calls
 * the program's real entry point, compiled with -Dmain=gae_prog_main. */
#include <stdint.h>
int gae_prog_main(int argc, char **argv);
int main(void){
    static char line[512]; static char *argv[16]; int argc = 0;
    uint32_t blk[2] = {(uint32_t)(uintptr_t)line, sizeof line - 1};
    register uint32_t r0 __asm__("r0") = 0x15; register uint32_t *r1 __asm__("r1") = blk;
    __asm__ volatile("bkpt 0xAB" : "+r"(r0) : "r"(r1) : "memory");
    if (r0 != 0) return 2;
    line[blk[1]] = 0;
    for (char *p = line; *p && argc < 15;) {
        while (*p == ' ') *p++ = 0;
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ') p++;
    }
    argv[argc] = 0;
    return gae_prog_main(argc, argv);
}
