#undef main   /* this file may be compiled together with -Dmain=gae_prog_main */
/* Cortex-M55 startup for QEMU mps3-an547 (bare metal, semihosting I/O).
 * Sets MSPLIM so a stack overflow faults instead of corrupting memory,
 * enables the FPU, initialises .data/.bss, paints the stack for high-water
 * measurement, then calls main() and exits through semihosting.
 * With -DGAE_UART_OUT (Renode build) output goes to a CMSDK APB UART at
 * 0x49303000 instead, exit prints "[exit N]" and halts, and newlib's
 * nosys stubs replace semihosting (no file access, no command line). */
#include <stdint.h>
#include <string.h>
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, __stack_limit, __stack_top, __heap_start, __heap_limit;
extern int main(void);
extern void initialise_monitor_handles(void);
extern void exit(int);
void Reset_Handler(void);
#ifdef GAE_UART_OUT
#define UART_DATA  (*(volatile uint32_t *)0x49303000u)
#define UART_STATE (*(volatile uint32_t *)0x49303004u)
#define UART_CTRL  (*(volatile uint32_t *)0x49303008u)
static void uart_putc(char c){ while (UART_STATE & 1u) {} UART_DATA = (uint8_t)c; }
static void sh_write0(const char *s){ while (*s) uart_putc(*s++); }
static void sh_exit(uint32_t code){
    char m[16] = "\n[exit   ]\n"; m[6] = (char)('0' + code / 100 % 10); m[7] = (char)('0' + code / 10 % 10); m[8] = (char)('0' + code % 10);
    sh_write0(m);
    for (;;) __asm__ volatile("wfi");
}
int _write(int fd, const char *b, int n){ (void)fd; for (int i = 0; i < n; i++) uart_putc(b[i]); return n; }
void _exit(int code){ sh_exit((uint32_t)code); for (;;) {} }
/* the remaining newlib hooks: no files on this board */
struct stat;
int _close(int fd){ (void)fd; return -1; }
int _fstat(int fd, struct stat *st){ (void)fd; (void)st; return -1; }
int _isatty(int fd){ return fd <= 2; }
int _lseek(int fd, int off, int whence){ (void)fd; (void)off; (void)whence; return -1; }
int _read(int fd, char *b, int n){ (void)fd; (void)b; (void)n; return 0; }
int _kill(int pid, int sig){ (void)pid; (void)sig; return -1; }
int _getpid(void){ return 1; }
#define initialise_monitor_handles() (UART_CTRL = 1u)
#else
static void sh_write0(const char *s){
    register uint32_t r0 __asm__("r0") = 0x04; register const char *r1 __asm__("r1") = s;
    __asm__ volatile("bkpt 0xAB" : "+r"(r0) : "r"(r1) : "memory");
}
static void sh_exit(uint32_t code){
    static uint32_t blk[2]; register uint32_t r0 __asm__("r0") = 0x20; register uint32_t *r1 __asm__("r1") = blk;
    blk[0] = 0x20026u; blk[1] = code;                   /* ADP_Stopped_ApplicationExit */
    __asm__ volatile("bkpt 0xAB" : "+r"(r0) : "r"(r1) : "memory");
    for (;;) {}
}
#endif
void Fault_Handler(void){
    uint32_t cfsr = *(volatile uint32_t *)0xE000ED28u;
    char m[64] = "\n*** FAULT CFSR=0x00000000\n";
    for (int i = 0; i < 8; i++) { unsigned d = (cfsr >> (28 - 4 * i)) & 15u; m[18 + i] = (char)(d < 10 ? '0' + d : 'A' + d - 10); }
    sh_write0(m);
    if (cfsr & (1u << 20)) sh_write0("*** STKOF: stack limit (MSPLIM) hit\n");
    sh_exit(99);
}
volatile uint32_t g_systick_wraps;
void SysTick_Handler(void){ g_systick_wraps++; }
static void Default_Handler(void){ Fault_Handler(); }
__attribute__((section(".isr_vector"), used))
void (*const g_vectors[16 + 32])(void) = {
    (void (*)(void))&__stack_top, Reset_Handler, Default_Handler, Fault_Handler, Fault_Handler, Fault_Handler,
    Fault_Handler, Fault_Handler, 0, 0, 0, Default_Handler, Default_Handler, 0, Default_Handler, SysTick_Handler,
};
#define STACK_PAINT 0xC5C5C5C5u
uint32_t gae_stack_high_water(void){
    const uint32_t *p = &__stack_limit;
    while (p < &__stack_top && *p == STACK_PAINT) p++;
    return (uint32_t)((uintptr_t)&__stack_top - (uintptr_t)p);
}
void gae_stack_repaint(void){
    uint32_t sp; __asm__ volatile("mov %0, sp" : "=r"(sp));
    for (uint32_t *p = &__stack_limit; (uintptr_t)p < sp - 64u; p++) *p = STACK_PAINT;
}
uint32_t gae_stack_size(void){ return (uint32_t)((uintptr_t)&__stack_top - (uintptr_t)&__stack_limit); }
void Reset_Handler(void){
    uint32_t *s, *d;
    __asm__ volatile("msr msplim, %0" :: "r"(&__stack_limit));
    *(volatile uint32_t *)0xE000ED88u |= (0xFu << 20);  /* CPACR: CP10/CP11 full access */
    __asm__ volatile("dsb\n isb");
    *(volatile uint32_t *)0xE000ED14u |= (1u << 4);     /* CCR.DIV_0_TRP */
    for (s = &_sidata, d = &_sdata; d < &_edata;) *d++ = *s++;
    for (d = &_sbss; d < &_ebss;) *d++ = 0;
    gae_stack_repaint();
    initialise_monitor_handles();
    exit(main());
}
/* newlib heap bounded by the linker's heap region (stdio only) */
static char *g_brk = (char *)&__heap_start;
void *_sbrk(int incr){
    char *old = g_brk;
    if (g_brk + incr > (char *)&__heap_limit) return (void *)-1;
    g_brk += incr; return old;
}
uint32_t gae_heap_used(void){ return (uint32_t)(g_brk - (char *)&__heap_start); }
