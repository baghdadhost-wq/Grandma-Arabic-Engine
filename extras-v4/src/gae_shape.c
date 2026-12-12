#include "gae_internal.h"
static int jt_of(uint32_t cp,char*jt){const gae_letter_t*L=gae_lookup_letter(cp);if(!L)return 0;*jt=L->jt;return 1;}
/* can this letter connect to the letter that follows it in memory (its left)? */
static int joins_left(char jt){return jt=='D'||jt=='C';}
/* can this letter receive a connection from the letter before it (its right)? */
static int joins_right(char jt){return jt=='D'||jt=='R'||jt=='C';}
int gae_shape_logical(const uint32_t *in, size_t n, uint32_t *out, size_t cap, size_t *outn){
    size_t o=0;
    for(size_t i=0;i<n;i++){
        uint32_t cp=in[i];
        /* find nearest non-transparent neighbours */
        long p=-1,q=-1;
        for(long j=(long)i-1;j>=0;j--){ if(!gae_is_transparent(in[j])){p=j;break;} }
        for(size_t j=i+1;j<n;j++){ if(!gae_is_transparent(in[j])){q=(long)j;break;} }
        char cjt; int is_letter=jt_of(cp,&cjt);
        if(!is_letter){ if(o>=cap)return GAE_E_BUFFER; out[o++]=cp; continue; }
        /* lam-alef ligature: handled at the lam position */
        if(cp==GAE_LAM && q>=0){
            uint32_t lig; char pjt;
            if(gae_lamalef_form(in[q],0,&lig)){
                int lam_joins_prev = (p>=0 && jt_of(in[p],&pjt) && joins_left(pjt));
                uint32_t finlig; gae_lamalef_form(in[q],1,&finlig);
                if(o>=cap)return GAE_E_BUFFER;
                out[o++]= lam_joins_prev?finlig:lig;
                /* skip the alef: advance i to q, emitting any transparent chars between (none expected) */
                for(size_t k=i+1;k<(size_t)q;k++){ if(o>=cap)return GAE_E_BUFFER; out[o++]=in[k]; }
                i=(size_t)q;
                continue;
            }
        }
        char pjt,qjt;
        int jp = (p>=0 && jt_of(in[p],&pjt) && joins_left(pjt) && joins_right(cjt));
        int jn = (q>=0 && jt_of(in[q],&qjt) && joins_left(cjt) && joins_right(qjt));
        if(o>=cap)return GAE_E_BUFFER;
        out[o++]=gae_shape_form(cp,jp,jn);
    }
    if(outn)*outn=o; return GAE_OK;
}
