#include "gae.h"
#include "gae_ctx.h"
#include <stdio.h>
#include <string.h>
#include <pthread.h>
static const char* S[]={
 "\xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7",                 /* مرحبا */
 "\xD9\x84\xD8\xAF\xD9\x8A\xD9\x83 15 WhatsApp",             /* لديك 15 WhatsApp */
 "\xD8\xA7\xD9\x84\xD9\x86\xD8\xB3\xD8\xA8\xD8\xA9 85%",     /* النسبة 85% */
 "(Hello) \xD9\x87\xD9\x86\xD8\xA7",                        /* (Hello) هنا */
};
static int fails=0;
static void eq(const char*t,const char*a,const char*b){ if(strcmp(a,b)){ printf("FAIL %s: ctx=<%s> stack=<%s>\n",t,a,b); fails++; } }
static gae_ctx_t G[4];
static void* worker(void*arg){ long id=(long)arg; char out[256];
  for(int it=0;it<20000;it++){ const char*s=S[(id+it)%4]; size_t ol;
    if(gae_process_utf8_ctx(&G[id],s,strlen(s),GAE_DIR_AUTO,out,sizeof out,&ol)!=GAE_OK){ fails++; return 0; } }
  return 0; }
int main(void){
  char a[256],b[256]; size_t la,lb;
  for(size_t i=0;i<sizeof S/sizeof*S;i++){ gae_ctx_t c;
    int r1=gae_process_utf8(S[i],strlen(S[i]),GAE_DIR_AUTO,a,sizeof a,&la);
    int r2=gae_process_utf8_ctx(&c,S[i],strlen(S[i]),GAE_DIR_AUTO,b,sizeof b,&lb);
    if(r1!=r2){ printf("FAIL rc %zu: %d vs %d\n",i,r1,r2); fails++; }
    else if(r1==GAE_OK){ a[la]=0; b[lb]=0; eq("match",b,a); }
  }
  pthread_t th[4];
  for(long i=0;i<4;i++) pthread_create(&th[i],0,worker,(void*)i);
  for(int i=0;i<4;i++) pthread_join(th[i],0);
  printf("test_ctx: 4 threads x 20000, %d failure(s). ctx size=%zu bytes\n",fails,sizeof(gae_ctx_t));
  return fails?1:0;
}
