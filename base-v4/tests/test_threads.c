#include "grandma_arabic.h"
#include <pthread.h>
#include <string.h>
#include <stdio.h>
static const char *IN="Hello مصطفى 85% لا اله الا الله (test) 2026/12/12";
static char REF[512]; static size_t REFLEN;
static volatile int errors=0;
static void *worker(void*arg){(void)arg;
    for(int i=0;i<20000;i++){ char o[512]; size_t ol;
        if(arabic_shape(IN,strlen(IN),o,sizeof o,&ol)!=GAE_OK){__sync_fetch_and_add(&errors,1);continue;}
        if(ol!=REFLEN||memcmp(o,REF,ol)!=0) __sync_fetch_and_add(&errors,1);
    } return 0;
}
int main(void){
    arabic_init();
    arabic_shape(IN,strlen(IN),REF,sizeof REF,&REFLEN);
    pthread_t t[8];
    for(int i=0;i<8;i++) pthread_create(&t[i],0,worker,0);
    for(int i=0;i<8;i++) pthread_join(t[i],0);
    printf("THREADS: 8 x 20000 concurrent shapes, mismatches/errors=%d\n",errors);
    return errors?1:0;
}
