#include "gae.h"
#include "gae_ctx.h"
#include "gae_font.h"
#include <stdio.h>
#include <string.h>
#include "real_font_metrics.h"   /* REAL_METRICS[], REAL_NMETRICS from FreeSerif */
/* Font using REAL FreeSerif advances; proves gae_text_measure uses per-glyph widths, not fixed. */
static const uint16_t rng[][2]={{0x0020,0x007E},{0xFE70,0xFEFF},{0x0660,0x0669}};
static const gae_font_t RealFont={"FreeSerif-real",12,rng,3,REAL_METRICS,0};
int main(void){
    gae_font_t f=RealFont; f.nmetrics=REAL_NMETRICS;
    gae_font_chain_reset(); gae_font_chain_add(&f);
    /* shape a real sentence, then measure with real advances */
    const char* s[]={ "\xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7",            /* مرحبا */
                      "\xD9\x84\xD8\xAF\xD9\x8A\xD9\x83 15 OK" };            /* لديك 15 OK */
    int fails=0;
    for(size_t i=0;i<2;i++){
        gae_ctx_t c; uint32_t vis[GAE_MAX_CPS]; size_t vn;
        /* decode->shape->bidi into visual codepoints */
        char tmp[256]; size_t ol;
        if(gae_process_utf8_ctx(&c,s[i],strlen(s[i]),GAE_DIR_AUTO,tmp,sizeof tmp,&ol)){fails++;continue;}
        size_t vln; if(gae_utf8_decode(tmp,ol,vis,GAE_MAX_CPS,&vln)){fails++;continue;}
        int w=0; int r=gae_text_measure(vis,vln,&w);
        if(r!=GAE_OK){fails++;continue;}   /* v4: status checked (v3 ignored it) */
        /* independent expected: sum of real advances per visual glyph (transparent=0, fallback=default) */
        int exp=0; for(size_t k=0;k<vln;k++){ exp+=gae_font_advance(gae_font_for(vis[k]),vis[k]); }
        printf("line %zu: measure=%dpx expected(sum real adv)=%dpx  %s\n",i,w,exp, (w==exp&&w>0)?"OK":"FAIL");
        if(!(w==exp&&w>0)) fails++;
        vn=vln;(void)vn;
    }
    /* measure must differ from a naive fixed-width count => proves real metrics in play */
    { gae_ctx_t c; uint32_t vis[GAE_MAX_CPS]; char tmp[256]; size_t ol,vln;
      gae_process_utf8_ctx(&c,s[1],strlen(s[1]),GAE_DIR_AUTO,tmp,sizeof tmp,&ol);
      gae_utf8_decode(tmp,ol,vis,GAE_MAX_CPS,&vln);
      int w=0; gae_text_measure(vis,vln,&w);
      int fixed=(int)vln*12;
      printf("variable-width check: real=%dpx vs fixed(%zu*12)=%dpx  %s\n",w,vln,fixed,(w!=fixed)?"OK (variable)":"FAIL (looks fixed)");
      if(w==fixed) fails++;
    }
    printf("test_realfont: %d failure(s)\n",fails);
    return fails?1:0;
}
