#include "gae.h"
#include "gae_lang.h"
#include "gae_font.h"
#include "gae_resource.h"
#include <stdio.h>
#include <string.h>

static int g_pass=0, g_fail=0;
#define CHECK(cond,msg) do{ if(cond){g_pass++;} else {g_fail++; printf("  FAIL: %s\n",msg);} }while(0)

/* ---- demo fonts (metrics are illustrative px advances) ---- */
static const uint16_t latin_r[][2]  = {{0x0020,0x007E},{0x00A0,0x024F}};
static const uint16_t arabic_r[][2] = {{0x0600,0x06FF},{0xFB50,0xFDFF},{0xFE70,0xFEFF}};
static const gae_font_t FONT_LATIN  = {"latin", 8, latin_r, 2, 0,0};
static const gae_font_t FONT_ARABIC = {"arabic",12, arabic_r,3, 0,0};

static size_t to32(const char*s,uint32_t*o,size_t cap){size_t n;gae_utf8_decode(s,strlen(s),o,cap,&n);return n;}
static int contains_cp(const uint32_t*a,size_t n,uint32_t cp){for(size_t i=0;i<n;i++)if(a[i]==cp)return 1;return 0;}
/* index of first occurrence of cp, or -1 */
static int idx_cp(const uint32_t*a,size_t n,uint32_t cp){for(size_t i=0;i<n;i++)if(a[i]==cp)return (int)i;return -1;}

static void vis32(const char*in,uint32_t*out,size_t*n){
    char v[1024]; size_t vn; gae_process_utf8(in,strlen(in),GAE_DIR_AUTO,v,sizeof v,&vn);
    gae_utf8_decode(v,vn,out,1024,n);
}

int main(void){
    uint32_t v[1024]; size_t vn;
    printf("GAE test suite v%s\n", gae_version());

    /* 1. shaping: medial/initial/final differ */
    CHECK(gae_shape_form(0x0628,0,0)==0xFE8F,"beh isolated");
    CHECK(gae_shape_form(0x0628,0,1)==0xFE91,"beh initial");
    CHECK(gae_shape_form(0x0628,1,1)==0xFE92,"beh medial");
    CHECK(gae_shape_form(0x0628,1,0)==0xFE90,"beh final");

    /* 2. lam-alef ligature present */
    vis32("لا", v,&vn);
    CHECK(contains_cp(v,vn,0xFEFB),"lam-alef isolated ligature FEFB");
    vis32("بلا", v,&vn);
    CHECK(contains_cp(v,vn,0xFEFC),"lam-alef final ligature FEFC after beh");

    /* 3. numbers stay LTR inside RTL (digits in order 1 then 5) */
    vis32("لديك 15 رسالة", v,&vn);
    { int i1=idx_cp(v,vn,'1'), i5=idx_cp(v,vn,'5');
      CHECK(i1>=0 && i5>=0 && i1<i5, "digits 1,5 remain LTR within RTL"); }

    /* 4. mixed: leading Latin keeps paragraph LTR, 'H' first */
    vis32("Hello مصطفى", v,&vn);
    CHECK(v[0]=='H', "mixed LTR paragraph starts with H");

    /* 5. harakat are transparent (no advance, don't break joining) */
    CHECK(gae_is_transparent(0x064B)==1, "fathatan transparent");
    CHECK(gae_is_transparent(0x0651)==1, "shadda transparent");
    { uint32_t in[]={0x0628,0x064F,0x062A}; uint32_t sv[8]; size_t sn;
      gae_shape_bidi(in,3,GAE_DIR_RTL,sv,8,&sn);
      /* beh should still be initial (joins the teh across the damma) */
      CHECK(sn==3,"shaped length keeps harakat"); }

    /* 6. the six grandma sentences all process OK and non-empty */
    const char*S[]={
      "مرحبا بكم في عالم الجدة",
      "جامعة النهرين – كلية هندسة المعلومات",
      "موعد المحاضرة الساعة 10:30 صباحا",
      "لديك 15 رسالة جديدة من WhatsApp",
      "Bluetooth متصل بنسبة 85%",
      "Hello مصطفى كيف حالك اليوم؟"};
    for(int i=0;i<6;i++){ char o[1024]; size_t ol;
      int r=gae_process_utf8(S[i],strlen(S[i]),GAE_DIR_AUTO,o,sizeof o,&ol);
      CHECK(r==GAE_OK && ol>0, "sentence processes"); }

    /* 7. language manager keeps ALL languages, Arabic added not replacing */
    gae_lang_reset();
    int en=gae_lang_register("en","English",GAE_DIR_LTR);
    int fr=gae_lang_register("fr","Francais",GAE_DIR_LTR);
    int ar=gae_lang_register("ar","Arabic",GAE_DIR_RTL);
    CHECK(en==0&&fr==1&&ar==2,"three languages registered with stable ids");
    CHECK(gae_lang_count()==3,"count is 3 (none replaced)");
    CHECK(gae_lang_register("ar","Arabic2",GAE_DIR_RTL)==ar,"re-register ar is idempotent");
    CHECK(gae_lang_count()==3,"still 3 after duplicate register");
    CHECK(gae_lang_active()->id==(uint16_t)en,"default active is first (English)");
    gae_lang_set_active((uint16_t)ar);
    CHECK(gae_lang_active()->dir==GAE_DIR_RTL,"active switched to Arabic RTL");

    /* 8. persistence round-trip restores active language */
    uint8_t blob[16]; size_t bl;
    CHECK(gae_lang_save(blob,sizeof blob,&bl)==GAE_OK,"lang save");
    gae_lang_set_active((uint16_t)en);
    CHECK(gae_lang_load(blob,bl)==GAE_OK,"lang load");
    CHECK(gae_lang_active()->id==(uint16_t)ar,"active restored to Arabic after load");

    /* 9. font measurement + fallback chain (Arabic primary, Latin fallback) */
    gae_font_chain_reset();
    gae_font_chain_add(&FONT_ARABIC);
    gae_font_chain_add(&FONT_LATIN);
    CHECK(gae_font_for(0x0645)==&FONT_ARABIC,"meem -> arabic font");
    CHECK(gae_font_for('A')==&FONT_LATIN,"A -> latin fallback");
    { uint32_t t[]={'A','B'}; int w; gae_text_measure(t,2,&w); CHECK(w==16,"2 latin glyphs = 16px"); }
    { uint32_t t[]={0x0645,0x064B}; int w; gae_text_measure(t,2,&w);
      CHECK(w==12,"meem(12)+harakat(0) = 12px"); }

    /* 10. word wrap */
    { uint32_t w32[256]; size_t wn=to32("one two three four five",w32,256);
      size_t starts[16]; int nl=gae_wrap(w32,wn,9,starts,16);
      CHECK(nl>=2,"wrap produces multiple lines at width 9"); }

    /* 11. resource manager: notifications/menus, ar with en fallback */
    gae_res_reset();
    gae_res_add(1,(uint16_t)en,"5 new messages");
    gae_res_add(1,(uint16_t)ar,"لديك 5 رسائل جديدة");
    gae_res_add(2,(uint16_t)en,"Settings");           /* no ar -> fallback */
    CHECK(strcmp(gae_res_get(1,(uint16_t)ar,(uint16_t)en),"لديك 5 رسائل جديدة")==0,"ar notif string");
    CHECK(strcmp(gae_res_get(2,(uint16_t)ar,(uint16_t)en),"Settings")==0,"menu falls back to en");

    printf("\nRESULT: %d passed, %d failed\n",g_pass,g_fail);
    return g_fail?1:0;
}
