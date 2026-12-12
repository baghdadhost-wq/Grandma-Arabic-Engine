#include "gae_font.h"
/* v3 legacy font metrics chain (global, not thread-safe). v4 code uses the
 * caller-owned gae_fontset_t in gae_bfont.h instead. */
static const gae_font_t *g_chain[GAE_MAX_FONTS]; static int g_nfonts=0;
int gae_font_covers(const gae_font_t*f,uint32_t cp){
    if(!f) return 0;
    for(int i=0;i<f->nranges;i++) if(cp>=f->ranges[i][0]&&cp<=f->ranges[i][1]) return 1;
    return 0;
}
int gae_font_advance(const gae_font_t*f,uint32_t cp){
    if(gae_is_transparent(cp)) return 0;          /* combining marks: no advance */
    if(!f) return 0;
    for(int i=0;i<f->nmetrics;i++) if(f->metrics[i].cp==cp) return f->metrics[i].advance;
    return f->default_advance;
}
void gae_font_chain_reset(void){g_nfonts=0;}
int gae_font_chain_add(const gae_font_t*f){if(g_nfonts>=GAE_MAX_FONTS) return GAE_E_RANGE; g_chain[g_nfonts++]=f; return GAE_OK;}
const gae_font_t *gae_font_for(uint32_t cp){
    for(int i=0;i<g_nfonts;i++) if(gae_font_covers(g_chain[i],cp)) return g_chain[i];
    return g_nfonts?g_chain[0]:0;                 /* fall back to primary */
}
int gae_text_measure(const uint32_t*v,size_t n,int*w){
    int sum=0;
    if(!v||!w) return GAE_E_ARG;
    for(size_t i=0;i<n;i++){ const gae_font_t*f=gae_font_for(v[i]); sum+=gae_font_advance(f,v[i]); }
    *w=sum; return GAE_OK;
}
