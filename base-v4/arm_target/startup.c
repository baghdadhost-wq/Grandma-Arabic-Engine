/* Minimal bare-metal Cortex-M startup: vector table + reset handler.
 * Demonstrates the engine linking into a firmware-style image. No libc. */
#include "gae.h"
extern unsigned long _estack;
int gae_demo_main(void);
static void Reset_Handler(void){ gae_demo_main(); for(;;){} }
static void Default_Handler(void){ for(;;){} }
__attribute__((section(".isr_vector"),used))
void (* const g_vectors[])(void) = {
    (void(*)(void))&_estack,  /* initial SP */
    Reset_Handler,            /* reset */
    Default_Handler,          /* NMI */
    Default_Handler           /* HardFault */
};
