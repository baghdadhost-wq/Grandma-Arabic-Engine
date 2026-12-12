#define _POSIX_C_SOURCE 199309L
#include "gae.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
int main(void){
    const char*s="موعد المحاضرة الساعة 10:30 صباحا لديك 15 رسالة من WhatsApp";
    char out[1024]; size_t ol; const int N=100000;
    struct timespec a,b; clock_gettime(CLOCK_MONOTONIC,&a);
    volatile int acc=0;
    for(int i=0;i<N;i++){ acc+=gae_process_utf8(s,strlen(s),GAE_DIR_AUTO,out,sizeof out,&ol); }
    clock_gettime(CLOCK_MONOTONIC,&b);
    double us=((b.tv_sec-a.tv_sec)*1e9+(b.tv_nsec-a.tv_nsec))/1000.0/N;
    size_t cps; { uint32_t t[256]; gae_utf8_decode(s,strlen(s),t,256,&cps); }
    printf("per-call %.3f us  (%zu cps, %d iters) acc=%d\n",us,cps,N,acc);
    return 0;
}
