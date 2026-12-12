#include "gae_internal.h"
gae_bc_t gae_bidi_class(uint32_t cp){
    if(cp>=0x0660&&cp<=0x0669) return BC_AN;
    if(cp>=0x06F0&&cp<=0x06F9) return BC_AN;
    if(cp>='0'&&cp<='9')       return BC_EN;
    if(gae_is_transparent(cp)) return BC_AL;
    if(gae_is_arabic(cp))      return BC_AL;
    if(cp>=0x05D0&&cp<=0x05EA) return BC_R;
    if((cp>='A'&&cp<='Z')||(cp>='a'&&cp<='z')) return BC_L;
    if(cp>=0x00C0&&cp<=0x024F) return BC_L;
    if(cp=='+'||cp=='-')       return BC_ES;
    if(cp=='#'||cp=='$'||cp=='%'||cp==0x00B0||cp==0x066A) return BC_ET;
    if(cp==','||cp=='.'||cp==':'||cp=='/'||cp==0x00A0||cp==0x066B||cp==0x066C) return BC_CS;
    if(cp==' '||cp=='\t'||cp=='\n') return BC_WS;
    return BC_ON;
}
void gae_bidi_levels(const uint32_t *s, size_t n, gae_dir_t base, uint8_t *lvl, int *base_out){
    int bl;
    if(base==GAE_DIR_RTL) bl=1; else if(base==GAE_DIR_LTR) bl=0; else {
        bl=0; for(size_t i=0;i<n;i++){gae_bc_t c=gae_bidi_class(s[i]); if(c==BC_L){bl=0;break;} if(c==BC_R||c==BC_AL){bl=1;break;}}
    }
    if(base_out)*base_out=bl;
    int even=(bl+1)&~1, odd=bl|1;
    gae_bc_t last_strong=(bl?BC_R:BC_L);
    for(size_t i=0;i<n;i++){
        gae_bc_t c=gae_bidi_class(s[i]);
        if(c==BC_L||c==BC_R||c==BC_AL) last_strong=c;
        if(c==BC_EN && last_strong==BC_AL) c=BC_AN;
        switch(c){
            case BC_L: lvl[i]=(uint8_t)even; break;
            case BC_R: case BC_AL: lvl[i]=(uint8_t)odd; break;
            case BC_EN: case BC_AN: lvl[i]=(uint8_t)even; break;
            default: lvl[i]=0xFF; break;
        }
    }
    /* W5-lite: an ET (e.g. % # $) run adjacent to a number joins the number (stays LTR with it) */
    for(size_t i=0;i<n;){
        if(lvl[i]!=0xFF || gae_bidi_class(s[i])!=BC_ET){ i++; continue; }
        size_t j=i; while(j<n && lvl[j]==0xFF && gae_bidi_class(s[j])==BC_ET) j++;
        int left_num  = (i>0)   && gae_bidi_class(s[i-1])!=BC_ET && lvl[i-1]!=0xFF && (gae_bidi_class(s[i-1])==BC_EN||gae_bidi_class(s[i-1])==BC_AN);
        int right_num = (j<n)   && (gae_bidi_class(s[j])==BC_EN||gae_bidi_class(s[j])==BC_AN);
        if(left_num||right_num){ for(size_t k=i;k<j;k++) lvl[k]=(uint8_t)even; }
        i=j;
    }
    /* remaining neutrals: surrounding level if equal, else base */
    for(size_t i=0;i<n;){
        if(lvl[i]!=0xFF){i++;continue;}
        size_t j=i; while(j<n && lvl[j]==0xFF) j++;
        int before=(i>0)?lvl[i-1]:bl, after=(j<n)?lvl[j]:bl;
        int v=(before==after)?before:bl;
        for(size_t k=i;k<j;k++) lvl[k]=(uint8_t)v;
        i=j;
    }
}
/* cluster-aware L2 reorder: a base letter + its following transparent marks move
 * as ONE unit and keep their internal order, so harakat never detach. RTL-level
 * brackets are mirrored (L4) so pairs around LTR words read correctly. */
void gae_bidi_reorder_buf(const uint32_t *s, const uint8_t *lvl, size_t n, uint32_t *out,
                          uint16_t *cs, uint16_t *cl, uint16_t *ci, uint8_t *cv){
    if(n==0) return;
    size_t nc=0;
    for(size_t i=0;i<n;){
        uint16_t st=(uint16_t)i++; while(i<n && gae_is_transparent(s[i])) i++;
        cs[nc]=st; cl[nc]=(uint16_t)(i-st); cv[nc]=lvl[st]; ci[nc]=(uint16_t)nc; nc++;
    }
    int maxl=0; for(size_t k=0;k<nc;k++) if(cv[k]>maxl) maxl=cv[k];
    for(int L=maxl; L>=1; L--){
        size_t k=0;
        while(k<nc){
            if(cv[ci[k]]>=L){
                size_t j=k; while(j<nc && cv[ci[j]]>=L) j++;
                for(size_t a=k,b=j-1;a<b;a++,b--){uint16_t t=ci[a];ci[a]=ci[b];ci[b]=t;}
                k=j;
            } else k++;
        }
    }
    size_t o=0;
    for(size_t k=0;k<nc;k++){ size_t c=ci[k];
        for(size_t t=0;t<cl[c];t++){ size_t p=cs[c]+t; uint32_t cp=s[p];
            if(lvl[p]&1){ uint32_t m=gae_mirror(cp); if(m!=cp) cp=m; }
            out[o++]=cp;
        }
    }
}
/* thin wrapper: stack scratch (reentrant, larger stack). Prefer the _buf/_ctx API on RAM-tight parts. */
void gae_bidi_reorder(const uint32_t *s, const uint8_t *lvl, size_t n, uint32_t *out){
    if(n==0) return;
    if(n>GAE_MAX_CPS){ for(size_t i=0;i<n;i++) out[i]=s[i]; return; }
    uint16_t cs[GAE_MAX_CPS], cl[GAE_MAX_CPS], ci[GAE_MAX_CPS]; uint8_t cv[GAE_MAX_CPS];
    gae_bidi_reorder_buf(s,lvl,n,out,cs,cl,ci,cv);
}
