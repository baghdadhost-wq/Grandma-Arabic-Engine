#include "gae_internal.h"
const gae_letter_t *gae_lookup_letter(uint32_t cp){
    for(int i=0;i<GAE_LETTER_COUNT;i++) if(GAE_LETTERS[i].base==cp) return &GAE_LETTERS[i];
    return 0;
}
int gae_is_transparent(uint32_t cp){
    for(int i=0;i<GAE_TRANSPARENT_RANGES;i++) if(cp>=GAE_TRANSPARENT[i][0]&&cp<=GAE_TRANSPARENT[i][1]) return 1;
    return 0;
}
int gae_is_arabic(uint32_t cp){
    if(cp>=0x0600&&cp<=0x06FF) return 1;      /* Arabic block */
    if(cp>=0xFB50&&cp<=0xFDFF) return 1;      /* Presentation Forms-A */
    if(cp>=0xFE70&&cp<=0xFEFF) return 1;      /* Presentation Forms-B */
    return 0;
}
int gae_lamalef_form(uint32_t alef, int final_form, uint32_t *out){
    for(int i=0;i<GAE_LAMALEF_COUNT;i++) if(GAE_LAMALEF[i].alef==alef){
        *out = final_form?GAE_LAMALEF[i].fin:GAE_LAMALEF[i].iso; return 1; }
    return 0;
}
/* exposed helper: choose presentation form for a base given adjacency */
uint32_t gae_shape_form(uint32_t base,int jp,int jn){
    const gae_letter_t*L=gae_lookup_letter(base); if(!L) return base;
    uint32_t iso=L->iso,fin=L->fin,ini=L->ini,med=L->med;
    if(jp&&jn&&med) return med;
    if(jn&&ini)     return ini;
    if(jp&&fin)     return fin;
    return iso?iso:base;
}

/* UAX#9 L4 bracket/paren mirroring for RTL runs */
uint32_t gae_mirror(uint32_t cp){
    switch(cp){
        case '(':return ')'; case ')':return '(';
        case '[':return ']'; case ']':return '[';
        case '{':return '}'; case '}':return '{';
        case '<':return '>'; case '>':return '<';
        case 0x00AB:return 0x00BB; case 0x00BB:return 0x00AB;
    }
    return cp;
}
