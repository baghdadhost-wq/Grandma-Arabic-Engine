#include "gae.h"
/* مرحبا (logical) -> shaped visual in RAM; result observable in .bss */
static const uint32_t MSG[5] = {0x0645,0x0631,0x062D,0x0628,0x0627};
volatile uint32_t g_out[16];
volatile uint32_t g_out_len;
volatile int      g_status;
int gae_demo_main(void){
    size_t n=0; uint32_t tmp[16];
    g_status = gae_shape_bidi(MSG,5,GAE_DIR_RTL,tmp,16,&n);
    for(size_t i=0;i<n && i<16;i++) g_out[i]=tmp[i];
    g_out_len=(uint32_t)n;
    return g_status;
}
