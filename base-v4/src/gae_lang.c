#include "gae_lang.h"
static int gae_streq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static gae_lang_t g_langs[GAE_MAX_LANGS];
static int g_count=0; static int g_active=-1;
static void cp(char*d,const char*s,size_t n){size_t i=0;for(;s&&s[i]&&i<n-1;i++)d[i]=s[i];d[i]=0;}
void gae_lang_reset(void){g_count=0;g_active=-1;}
int gae_lang_register(const char*code,const char*name,gae_dir_t dir){
    if(!code||!name) return GAE_E_ARG;
    int ex=gae_lang_find(code); if(ex>=0) return ex;            /* keep existing, no dup */
    if(g_count>=GAE_MAX_LANGS) return GAE_E_RANGE;
    gae_lang_t*L=&g_langs[g_count];
    L->id=(uint16_t)g_count; cp(L->code,code,8); cp(L->name,name,32); L->dir=dir;
    if(g_active<0) g_active=L->id;
    return g_count++;
}
int gae_lang_count(void){return g_count;}
const gae_lang_t *gae_lang_get(int i){return (i>=0&&i<g_count)?&g_langs[i]:0;}
int gae_lang_find(const char*code){for(int i=0;i<g_count;i++) if(gae_streq(g_langs[i].code,code)) return g_langs[i].id; return GAE_E_RANGE;}
int gae_lang_set_active(uint16_t id){if(id>=g_count) return GAE_E_RANGE; g_active=id; return GAE_OK;}
const gae_lang_t *gae_lang_active(void){return (g_active>=0)?&g_langs[g_active]:0;}
int gae_lang_save(uint8_t*b,size_t cap,size_t*len){
    if(cap<5) return GAE_E_BUFFER;
    b[0]='G';b[1]='L';b[2]='1';b[3]=(uint8_t)(g_active<0?0xFF:g_active);b[4]=(uint8_t)g_count;
    if(len)*len=5;
    return GAE_OK;
}
int gae_lang_load(const uint8_t*b,size_t len){
    uint8_t a;
    if(len<5||b[0]!='G'||b[1]!='L'||b[2]!='1') return GAE_E_ARG;
    a=b[3]; if(a!=0xFF&&a<g_count) g_active=a; return GAE_OK;
}
