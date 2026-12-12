#include "gae_internal.h"
#include "gae_ctx.h"
const char *gae_version(void){ return GAE_VERSION_STR; }
int gae_shape_bidi(const uint32_t *logical,size_t n,gae_dir_t base,uint32_t *visual,size_t cap,size_t *out_len){
    if(!logical||!visual) return GAE_E_ARG;
    uint32_t shaped[GAE_MAX_CPS]; if(n>GAE_MAX_CPS) return GAE_E_RANGE;
    size_t sn; int r=gae_shape_logical(logical,n,shaped,GAE_MAX_CPS,&sn); if(r) return r;
    if(sn>cap) return GAE_E_BUFFER;
    uint8_t lvl[GAE_MAX_CPS]; int bl;
    gae_bidi_levels(shaped,sn,base,lvl,&bl);
    gae_bidi_reorder(shaped,lvl,sn,visual);
    if(out_len)*out_len=sn; return GAE_OK;
}
int gae_process_utf8(const char *in,size_t in_len,gae_dir_t base,char *out,size_t out_cap,size_t *out_len){
    uint32_t logical[GAE_MAX_CPS],visual[GAE_MAX_CPS];
    size_t ln; int r=gae_utf8_decode(in,in_len,logical,GAE_MAX_CPS,&ln); if(r) return r;
    size_t vn; r=gae_shape_bidi(logical,ln,base,visual,GAE_MAX_CPS,&vn); if(r) return r;
    return gae_utf32_encode(visual,vn,out,out_cap,out_len);
}

/* --- Caller-owned context variants: no large stack frames, no statics.
 *     One gae_ctx_t per concurrent task => thread-safe with minimal stack. --- */
int gae_shape_bidi_ctx(gae_ctx_t *ctx,const uint32_t *logical,size_t n,gae_dir_t base,
                       uint32_t *visual,size_t cap,size_t *out_len){
    if(!ctx||!logical||!visual) return GAE_E_ARG;
    if(n>GAE_MAX_CPS) return GAE_E_RANGE;
    size_t sn; int r=gae_shape_logical(logical,n,ctx->shaped,GAE_MAX_CPS,&sn); if(r) return r;
    if(sn>cap) return GAE_E_BUFFER;
    int bl; gae_bidi_levels(ctx->shaped,sn,base,ctx->lvl,&bl);
    gae_bidi_reorder_buf(ctx->shaped,ctx->lvl,sn,visual,ctx->cs,ctx->cl,ctx->ci,ctx->cv);
    if(out_len)*out_len=sn; return GAE_OK;
}
int gae_process_utf8_ctx(gae_ctx_t *ctx,const char *in,size_t in_len,gae_dir_t base,
                         char *out,size_t out_cap,size_t *out_len){
    if(!ctx) return GAE_E_ARG;
    size_t ln; int r=gae_utf8_decode(in,in_len,ctx->logical,GAE_MAX_CPS,&ln); if(r) return r;
    size_t vn; r=gae_shape_bidi_ctx(ctx,ctx->logical,ln,base,ctx->visual,GAE_MAX_CPS,&vn); if(r) return r;
    return gae_utf32_encode(ctx->visual,vn,out,out_cap,out_len);
}

/* v4.0: options-driven pipeline (digit mapping + base dir) on a caller context. */
int gae_process_utf8_opts(gae_ctx_t *ctx,const char *in,size_t in_len,const gae_opts_t *opts,
                          char *out,size_t out_cap,size_t *out_len){
    if(!ctx) return GAE_E_ARG;
    gae_dir_t base = opts ? opts->base_dir : GAE_DIR_AUTO;
    gae_digit_mode_t dm = opts ? opts->digits : GAE_DIGITS_KEEP;
    size_t ln; int r=gae_utf8_decode(in,in_len,ctx->logical,GAE_MAX_CPS,&ln); if(r) return r;
    if(dm!=GAE_DIGITS_KEEP){ r=gae_map_digits(ctx->logical,ln,dm,ctx->logical,GAE_MAX_CPS,&ln); if(r) return r; }
    size_t vn; r=gae_shape_bidi_ctx(ctx,ctx->logical,ln,base,ctx->visual,GAE_MAX_CPS,&vn); if(r) return r;
    return gae_utf32_encode(ctx->visual,vn,out,out_cap,out_len);
}

int gae_wrap(const uint32_t *logical,size_t n,size_t max_cols,size_t *starts,size_t cap){
    if(!logical||!starts||max_cols==0) return GAE_E_ARG;
    size_t nl=0, col=0, line_start=0, last_break=(size_t)-1;
    if(cap==0) return GAE_E_BUFFER;
    starts[nl++]=0;
    for(size_t i=0;i<n;i++){
        uint32_t cp=logical[i];
        if(cp==' '||cp==0x0020) last_break=i;
        size_t w=gae_is_transparent(cp)?0:1;
        if(col+w>max_cols){
            size_t brk = (last_break!=(size_t)-1 && last_break>line_start)? last_break+1 : i;
            if(nl>=cap) return GAE_E_BUFFER;
            starts[nl++]=brk; line_start=brk; last_break=(size_t)-1;
            col=0; for(size_t k=brk;k<=i;k++) if(!gae_is_transparent(logical[k])) col++;
        } else col+=w;
    }
    return (int)nl;
}
