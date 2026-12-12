#include "gae_lvgl.h"
#include "gae_ctx.h"

/* v4.0: route the stack-light context API instead of the old stack-heavy
 * gae_process_utf8(). The caller owns one gae_ctx_t (static/pool/stack); this keeps
 * the call path tiny and thread-safe (one ctx per task). */
int gae_lvgl_prepare_ctx(gae_ctx_t *ctx,const char *logical,size_t n,
                         char *out,size_t cap,size_t *outn){
    if(!ctx) return GAE_E_ARG;
    return gae_process_utf8_ctx(ctx,logical,n,GAE_DIR_AUTO,out,cap,outn);
}

/* Back-compat shim: keeps the old signature working. It allocates one context on
 * the stack only here (callers who care about stack use *_ctx above). */
int gae_lvgl_prepare(const char *logical,size_t n,char *out,size_t cap,size_t *outn){
    static gae_ctx_t s_ctx; /* file-scope scratch; prepare() is a convenience path */
    return gae_process_utf8_ctx(&s_ctx,logical,n,GAE_DIR_AUTO,out,cap,outn);
}

#ifdef GAE_WITH_LVGL
#include <string.h>
void gae_lvgl_set_label(lv_obj_t *label,const char *logical){
    static gae_ctx_t s_ctx;
    char buf[512]; size_t ol;
    if(gae_process_utf8_ctx(&s_ctx,logical,strlen(logical),GAE_DIR_AUTO,buf,sizeof buf,&ol)!=GAE_OK) return;
    buf[ol]=0;
    lv_obj_set_style_base_dir(label, LV_BASE_DIR_LTR, 0); /* text already visual-ordered */
    lv_label_set_text(label, buf);
}
#endif
