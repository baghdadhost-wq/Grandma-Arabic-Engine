#include "gae_resource.h"
static gae_string_t g_tab[GAE_MAX_STRINGS]; static int g_n=0;
void gae_res_reset(void){g_n=0;}
int gae_res_add(uint16_t id,uint16_t lang,const char*s){
    if(!s) return GAE_E_ARG;
    if(g_n>=GAE_MAX_STRINGS) return GAE_E_RANGE;
    g_tab[g_n].id=id; g_tab[g_n].lang_id=lang; g_tab[g_n].utf8=s; return g_n++;
}
const char *gae_res_get(uint16_t id,uint16_t lang,uint16_t deflang){
    const char*def=0;
    for(int i=0;i<g_n;i++){ if(g_tab[i].id==id){ if(g_tab[i].lang_id==lang) return g_tab[i].utf8; if(g_tab[i].lang_id==deflang) def=g_tab[i].utf8; } }
    return def;
}
int gae_res_count(void){return g_n;}
