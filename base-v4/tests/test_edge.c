#include "grandma_arabic.h"
#include <stdio.h>
#include <string.h>
static int P=0,F=0;
#define CK(c,m) do{ if(c)P++; else {F++;printf("  FAIL %s\n",m);} }while(0)
int main(void){
    char o[2048]; size_t ol;
    CK(arabic_init()>=0,"arabic_init registers Arabic");
    /* v4: was "3.0.0" in v3 */
    CK(strcmp(arabic_version(),"4.0.0")==0,"version");
    /* detect */
    CK(arabic_detect("Hello",5)==0,"detect: pure latin -> 0");
    CK(arabic_detect("مرحبا",strlen("مرحبا"))==1,"detect: arabic -> 1");
    /* empty input */
    CK(arabic_shape("",0,o,sizeof o,&ol)==GAE_OK && ol==0,"empty text ok");
    /* invalid UTF-8 rejected, not crashing */
    { const char bad[]={(char)0xFF,(char)0xFE,0}; CK(arabic_shape(bad,2,o,sizeof o,&ol)==GAE_E_UTF8,"invalid utf8 -> E_UTF8"); }
    /* new required sentences all process */
    const char*NS[]={
      "الأستاذ مصطفى علي عبدالكريم",
      "التاريخ 2026/12/12 والوقت 07:30 AM",
      "السلام عليكم ورحمة الله وبركاته",
      "وزارة التعليم العالي والبحث العلمي"};
    for(int i=0;i<4;i++) CK(arabic_shape(NS[i],strlen(NS[i]),o,sizeof o,&ol)==GAE_OK&&ol>0,"new sentence");
    /* very long text (repeat), bounded by GAE_MAX_CPS */
    { char big[4096]; size_t k=0; for(;k<1500;k++) big[k]='x'; big[k]=0;
      int r=arabic_shape(big,k,o,sizeof o,&ol);
      CK(r==GAE_E_BUFFER||r==GAE_E_RANGE,"over-long text rejected by bounds check"); }
    /* buffer-bounds: tiny output buffer -> E_BUFFER, no overflow */
    { char tiny[4]; size_t t; CK(arabic_shape("مرحبا بالعالم",strlen("مرحبا بالعالم"),tiny,sizeof tiny,&t)==GAE_E_BUFFER,"tiny out buffer -> E_BUFFER"); }
    /* multiline wrap */
    { size_t st[32]; int nl=arabic_wrap("one two three four five six",strlen("one two three four five six"),9,st,32);
      CK(nl>=2,"wrap -> multiple lines"); }
    /* language switch at runtime keeps Arabic working regardless of UI lang */
    { int en=gae_lang_find("en"); if(en<0) en=gae_lang_register("en","English",GAE_DIR_LTR);
      gae_lang_set_active((uint16_t)en);
      CK(arabic_shape("مرحبا",strlen("مرحبا"),o,sizeof o,&ol)==GAE_OK&&ol>0,"arabic works while UI=en"); }
    /* repeated runs stable */
    { int bad=0; for(int i=0;i<5000;i++) if(arabic_shape("Hello مصطفى 85%",strlen("Hello مصطفى 85%"),o,sizeof o,&ol)!=GAE_OK) bad++;
      CK(bad==0,"5000 repeated runs, 0 errors"); }
    /* measure needs a font chain */
    { static const uint16_t ar[][2]={{0x0600,0x06FF},{0xFE70,0xFEFF}}; static const gae_font_t FA={"ar",12,ar,2,0,0};
      gae_font_chain_reset(); gae_font_chain_add(&FA);
      int w=-1; arabic_shape("مرحبا",strlen("مرحبا"),o,sizeof o,&ol);
      CK(arabic_measure(o,ol,&w)==GAE_OK && w>0,"measure visual width > 0"); }

    /* %85 vs 85%.
     * v3 expected the visual string "...85%" in an RTL paragraph. That was a
     * non-standard v3 special case. v4 follows UAX #9 exactly (W2: digits after
     * an Arabic letter become AN, so W5 does not attach '%' to them); the visual
     * string is "%85 ..." - the same result as web browsers, and what the
     * official BidiCharacterTest expects. Apps that want the LTR look wrap the
     * number in LRI..PDI (U+2066..U+2069), checked here too. */
    { char v[256]; size_t vl; arabic_shape("نسبة 85%",strlen("نسبة 85%"),v,sizeof v,&vl); v[vl]=0;
      char*pc=strchr(v,'%'); CK(pc && pc[1]=='8',"UAX #9: percent left of 85 in RTL paragraph");
      arabic_shape("نسبة \xE2\x81\xA6" "85%" "\xE2\x81\xA9",strlen("نسبة \xE2\x81\xA6" "85%" "\xE2\x81\xA9"),v,sizeof v,&vl); v[vl]=0;
      CK(strstr(v,"85%")!=NULL,"LRI..PDI keeps 85% in LTR order"); }
    /* bracket mirroring around an English word inside Arabic (RTL) */
    { char v[256]; size_t vl; const char*in="قال (Hello) هنا"; arabic_shape(in,strlen(in),v,sizeof v,&vl); v[vl]=0;
      char*op=strchr(v,'('), *cl=strchr(v,')'), *h=strstr(v,"Hello");
      CK(op&&cl&&h && op<h && h<cl,"brackets around English NOT flipped: (Hello)"); }
    /* harakat stays attached to its base after reorder (base cp immediately precedes mark) */
    { uint32_t in[]={0x0628,0x064F,0x062A,0x064E}; uint32_t vis[8]; size_t vn;
      gae_shape_bidi(in,4,GAE_DIR_RTL,vis,8,&vn);
      int ok=1; for(size_t i=0;i<vn;i++) if(i>0 && (0x064B<=vis[i]&&vis[i]<=0x0652)){ /* a mark */ uint32_t prev=vis[i-1]; if(!(prev>=0xFE70&&prev<=0xFEFF)&&!(prev>=0x0600&&prev<=0x06FF)) ok=0; }
      CK(vn>=4 && ok,"harakat follow a base letter, not detached"); }
    /* real per-glyph font metrics (not a constant): wide vs narrow advance respected */
    { static const uint16_t rg[][2]={{0x0600,0x06FF},{0xFE70,0xFEFF}};
      static const gae_glyph_metric_t gm[]={{0xFEDF,20}}; /* lam initial wide */
      static const gae_font_t FM={"ar",8,rg,2,gm,1};
      gae_font_chain_reset(); gae_font_chain_add(&FM);
      int wlam=gae_font_advance(&FM,0xFEDF), wdef=gae_font_advance(&FM,0xFE91);
      CK(wlam==20 && wdef==8 && wlam!=wdef,"font metrics are per-glyph, not constant"); }

    arabic_deinit();
    printf("EDGE: %d passed, %d failed\n",P,F);
    return F?1:0;
}
