#include "gae.h"
#include <stdio.h>
#include <string.h>
int main(int argc,char**argv){
    if(argc<2) return 1;
    char out[4096]; size_t ol;
    int r=gae_process_utf8(argv[1],strlen(argv[1]),GAE_DIR_AUTO,out,sizeof out,&ol);
    if(r!=GAE_OK){ fprintf(stderr,"err %d\n",r); return 2; }
    fwrite(out,1,ol,stdout); return 0;
}
