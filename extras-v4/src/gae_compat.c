#include "grandma_arabic.h"
#include "gae_resource.h"
int arabic_init(void){
    int ar = gae_lang_find("ar");
    if(ar<0) ar = gae_lang_register("ar","Arabic",GAE_DIR_RTL); /* add, never replace */
    return ar;
}
void arabic_deinit(void){ /* no resources to free (no heap) */ }
const char *arabic_version(void){ return gae_version(); }
int arabic_detect(const char *s,size_t n){
    uint32_t buf[GAE_MAX_CPS]; size_t m;
    if(gae_utf8_decode(s,n,buf,GAE_MAX_CPS,&m)!=GAE_OK) return GAE_E_UTF8;
    for(size_t i=0;i<m;i++) if(gae_is_arabic(buf[i])) return 1;
    return 0;
}
/* shape = full shape+bidi (presentation forms + visual order) */
int arabic_shape(const char *in,size_t n,char *out,size_t cap,size_t *ol){
    return gae_process_utf8(in,n,GAE_DIR_AUTO,out,cap,ol);
}
int arabic_render(const char *in,size_t n,char *out,size_t cap,size_t *ol){
    return gae_process_utf8(in,n,GAE_DIR_AUTO,out,cap,ol);
}
int arabic_bidi(const char *in,size_t n,gae_dir_t base,char *out,size_t cap,size_t *ol){
    return gae_process_utf8(in,n,base,out,cap,ol);
}
int arabic_measure(const char *vis,size_t n,int *w){
    uint32_t buf[GAE_MAX_CPS]; size_t m;
    int r=gae_utf8_decode(vis,n,buf,GAE_MAX_CPS,&m); if(r) return r;
    return gae_text_measure(buf,m,w);
}
int arabic_wrap(const char *in,size_t n,size_t max_cols,size_t *starts,size_t cap){
    uint32_t buf[GAE_MAX_CPS]; size_t m;
    int r=gae_utf8_decode(in,n,buf,GAE_MAX_CPS,&m); if(r) return r;
    return gae_wrap(buf,m,max_cols,starts,cap);
}
