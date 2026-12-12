/* Automated tests for the lv_arabic library. */
#include "lv_arabic.h"
#include <stdio.h>
#include <string.h>

static int fails=0;
#define CHECK(c,msg) do{ if(!(c)){ printf("FAIL: %s\n",msg); fails++; } }while(0)

static const uint16_t RANGES[][2]={{0x20,0x7E},{0x0600,0x06FF},{0xFB50,0xFEFF}};
static const gae_font_t FONT={ "test", 10, RANGES, 3, 0, 0 };

static size_t u32(const char*s,uint32_t*o,size_t cap){ size_t n=0; gae_utf8_decode(s,strlen(s),o,cap,&n); return n; }

int main(void){
    lv_arabic_t a; lv_arabic_init(&a);

    /* 1. basic shape: "مرحبا" -> non-empty visual string, round-trips as UTF-8 */
    char out[512];
    CHECK(lv_arabic_shape(&a,"مرحبا",out,sizeof out)==GAE_OK,"shape ok");
    CHECK(strlen(out)>0,"shape non-empty");
    uint32_t v[64]; size_t vn=u32(out,v,64);
    CHECK(vn>0,"decodes");
    /* presentation forms expected (U+FE70..FEFF) for a connected word */
    int pf=0; for(size_t i=0;i<vn;i++) if(v[i]>=0xFE70&&v[i]<=0xFEFF) pf++;
    CHECK(pf>0,"produced presentation forms");

    /* 2. mixed Arabic/English/number stays intact and digits map when asked */
    lv_arabic_set_digits(&a,GAE_DIGITS_ARABIC_INDIC);
    CHECK(lv_arabic_shape(&a,"السعر 85% USD",out,sizeof out)==GAE_OK,"mixed ok");
    vn=u32(out,v,64);
    int sawAI=0,sawLatin=0;
    for(size_t i=0;i<vn;i++){ if(v[i]>=0x0660&&v[i]<=0x0669)sawAI=1; if(v[i]=='U'||v[i]=='S'||v[i]=='D')sawLatin=1; }
    CHECK(sawAI,"digits mapped to Arabic-Indic");
    CHECK(sawLatin,"latin preserved");
    lv_arabic_set_digits(&a,GAE_DIGITS_KEEP);

    /* 3. measure > 0 and scales with length */
    int w1,w2;
    CHECK(lv_arabic_measure(&a,"مرحبا",&FONT,&w1)==GAE_OK && w1>0,"measure1");
    CHECK(lv_arabic_measure(&a,"مرحبا مرحبا",&FONT,&w2)==GAE_OK && w2>w1,"measure longer wider");

    /* 4. wrap into multiple lines, each fits */
    char lines[1024]; uint16_t off[16];
    int nl=lv_arabic_wrap(&a,"هذا نص عربي طويل جدا للاختبار",60,&FONT,lines,sizeof lines,off,16);
    CHECK(nl>1,"wrap multiple lines");
    int allfit=1;
    for(int i=0;i<nl;i++){
        const char *ls=lines+off[i];
        uint32_t lv[128]; size_t ls_n=u32(ls,lv,128);
        int wpx; gae_text_measure_font(&FONT,lv,ls_n,&wpx);
        if(wpx>60+10) allfit=0;
    }
    CHECK(allfit,"wrapped lines fit");

    /* 5. justify grows a line toward target without overshoot */
    int basew; lv_arabic_measure(&a,"ببب",&FONT,&basew);
    CHECK(lv_arabic_justify(&a,"ببب",basew+20,&FONT,out,sizeof out)==GAE_OK,"justify ok");
    vn=u32(out,v,64);
    int jw; gae_text_measure_font(&FONT,v,vn,&jw);
    CHECK(jw<=basew+20,"justify no overshoot");
    CHECK(jw>=basew,"justify did not shrink");

    /* 6. empty input is handled */
    CHECK(lv_arabic_shape(&a,"",out,sizeof out)==GAE_OK && out[0]==0,"empty ok");

    if(fails==0) printf("test_lv_arabic: ALL PASS (lib %s, engine %s)\n",lv_arabic_version(),gae_version());
    else printf("test_lv_arabic: %d FAILURES\n",fails);
    return fails?1:0;
}
