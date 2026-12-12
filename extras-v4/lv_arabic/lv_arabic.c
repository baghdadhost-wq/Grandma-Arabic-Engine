#include "lv_arabic.h"
#include <string.h>

void lv_arabic_init(lv_arabic_t *a){
    if(!a) return;
    a->opts.base_dir = GAE_DIR_AUTO;
    a->opts.digits   = GAE_DIGITS_KEEP;
}
void lv_arabic_set_base_dir(lv_arabic_t *a, gae_dir_t d){ if(a) a->opts.base_dir=d; }
void lv_arabic_set_digits  (lv_arabic_t *a, gae_digit_mode_t m){ if(a) a->opts.digits=m; }

const char *lv_arabic_version(void){ return LV_ARABIC_VERSION_STR; }

int lv_arabic_shape_n(lv_arabic_t *a,const char *in,size_t in_len,
                      char *out,size_t cap,size_t *out_len){
    if(!a||!in||!out||cap==0) return GAE_E_ARG;
    size_t on=0;
    int r=gae_process_utf8_opts(&a->ctx,in,in_len,&a->opts,out,cap-1,&on);
    if(r) return r;
    out[on]=0;
    if(out_len)*out_len=on;
    return GAE_OK;
}
int lv_arabic_shape(lv_arabic_t *a,const char *in,char *out,size_t cap){
    return lv_arabic_shape_n(a,in,in?strlen(in):0,out,cap,0);
}

int lv_arabic_measure(lv_arabic_t *a,const char *in,const gae_font_t *font,int *width_px){
    if(!a||!in||!width_px) return GAE_E_ARG;
    /* decode -> optional digit map -> shape+bidi to visual -> measure */
    size_t ln; int r=gae_utf8_decode(in,strlen(in),a->ctx.logical,GAE_MAX_CPS,&ln); if(r) return r;
    if(a->opts.digits!=GAE_DIGITS_KEEP){
        r=gae_map_digits(a->ctx.logical,ln,a->opts.digits,a->ctx.logical,GAE_MAX_CPS,&ln); if(r) return r;
    }
    size_t vn; r=gae_shape_bidi_ctx(&a->ctx,a->ctx.logical,ln,a->opts.base_dir,a->ctx.visual,GAE_MAX_CPS,&vn); if(r) return r;
    return gae_text_measure_font(font,a->ctx.visual,vn,width_px);
}

int lv_arabic_wrap(lv_arabic_t *a,const char *in,int max_px,const gae_font_t *font,
                   char *out,size_t cap,uint16_t *line_off,int max_lines){
    if(!a||!in||!out||!line_off||max_lines<=0||cap==0) return GAE_E_ARG;
    size_t ln; int r=gae_utf8_decode(in,strlen(in),a->ctx.logical,GAE_MAX_CPS,&ln); if(r) return r;
    if(a->opts.digits!=GAE_DIGITS_KEEP){
        r=gae_map_digits(a->ctx.logical,ln,a->opts.digits,a->ctx.logical,GAE_MAX_CPS,&ln); if(r) return r;
    }
    /* line starts into the logical array */
    size_t starts[64];
    int nl=gae_wrap_px(a->ctx.logical,ln,max_px,font,starts,(size_t)(max_lines<64?max_lines:64));
    if(nl<0) return nl;
    if(nl>max_lines) nl=max_lines;

    size_t off=0;
    for(int i=0;i<nl;i++){
        size_t s=starts[i], e=(i+1<nl)?starts[i+1]:ln;
        /* trim one leading space left by the break */
        if(s<e && a->ctx.logical[s]==' ') s++;
        size_t vn;
        r=gae_shape_bidi_ctx(&a->ctx,a->ctx.logical+s,e-s,a->opts.base_dir,a->ctx.visual,GAE_MAX_CPS,&vn);
        if(r) return r;
        size_t wrote=0;
        if(off>=cap) return GAE_E_BUFFER;
        line_off[i]=(uint16_t)off;
        r=gae_utf32_encode(a->ctx.visual,vn,out+off,cap-off-1,&wrote);
        if(r) return r;
        off+=wrote; out[off++]=0;   /* NUL-terminate each line */
    }
    return nl;
}

int lv_arabic_justify(lv_arabic_t *a,const char *in,int target_px,const gae_font_t *font,
                      char *out,size_t cap){
    if(!a||!in||!out||cap==0) return GAE_E_ARG;
    size_t ln; int r=gae_utf8_decode(in,strlen(in),a->ctx.logical,GAE_MAX_CPS,&ln); if(r) return r;
    if(a->opts.digits!=GAE_DIGITS_KEEP){
        r=gae_map_digits(a->ctx.logical,ln,a->opts.digits,a->ctx.logical,GAE_MAX_CPS,&ln); if(r) return r;
    }
    size_t vn; r=gae_shape_bidi_ctx(&a->ctx,a->ctx.logical,ln,a->opts.base_dir,a->ctx.visual,GAE_MAX_CPS,&vn); if(r) return r;
    /* justify into ctx.shaped (free scratch), then encode */
    size_t jn; r=gae_kashida_justify(a->ctx.visual,vn,target_px,font,a->ctx.shaped,GAE_MAX_CPS,&jn); if(r) return r;
    size_t wrote=0; r=gae_utf32_encode(a->ctx.shaped,jn,out,cap-1,&wrote); if(r) return r;
    out[wrote]=0; return GAE_OK;
}

#if defined(GAE_WITH_LVGL) && GAE_WITH_LVGL
void lv_arabic_label(lv_arabic_t *a,lv_obj_t *label,const char *logical){
    char buf[512];
    if(lv_arabic_shape(a,logical,buf,sizeof buf)!=GAE_OK) return;
    lv_obj_set_style_base_dir(label, LV_BASE_DIR_LTR, 0);
    lv_label_set_text(label, buf);
}
#endif
