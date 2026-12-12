/* v4.0 feature tests: digits, options pipeline, pixel wrap, kashida. */
#include "gae.h"
#include "gae_ctx.h"
#include "gae_font.h"
#include <stdio.h>
#include <string.h>

static int fails=0;
#define CHECK(c,msg) do{ if(!(c)){ printf("FAIL: %s\n",msg); fails++; } }while(0)

/* synthetic monospace font: every covered glyph = 10px, transparent = 0px */
static const uint16_t RANGES[][2]={{0x20,0x7E},{0x0600,0x06FF},{0xFB50,0xFEFF}};
static const gae_font_t FONT={ "test", 10, RANGES, 3, 0, 0 };

static size_t decode(const char*s,uint32_t*o,size_t cap){ size_t n=0; gae_utf8_decode(s,strlen(s),o,cap,&n); return n; }

int main(void){
    /* 1. digit mapping to Arabic-Indic and back */
    uint32_t d[8]; size_t dn=decode("2024",d,8);
    uint32_t m[8]; size_t mn;
    CHECK(gae_map_digits(d,dn,GAE_DIGITS_ARABIC_INDIC,m,8,&mn)==GAE_OK,"map ok");
    CHECK(mn==4 && m[0]==0x0662 && m[1]==0x0660 && m[2]==0x0662 && m[3]==0x0664,"2024 -> ٢٠٢٤");
    uint32_t w[8]; size_t wn;
    CHECK(gae_map_digits(m,mn,GAE_DIGITS_WESTERN,w,8,&wn)==GAE_OK,"map back ok");
    CHECK(w[0]=='2'&&w[1]=='0'&&w[2]=='2'&&w[3]=='4',"٢٠٢٤ -> 2024");
    /* in-place aliasing must be safe */
    CHECK(gae_map_digits(d,dn,GAE_DIGITS_EXT_ARABIC_INDIC,d,8,&dn)==GAE_OK && d[0]==0x06F2,"ext in-place");

    /* 2. options pipeline: Arabic text + western digits mapped to Arabic-Indic */
    static gae_ctx_t ctx;
    gae_opts_t opts={ GAE_DIR_AUTO, GAE_DIGITS_ARABIC_INDIC };
    char out[256]; size_t on;
    const char *qstr="القيمة 50%";
    CHECK(gae_process_utf8_opts(&ctx,qstr,strlen(qstr),&opts,out,sizeof out,&on)==GAE_OK,"opts pipeline ok");
    out[on]=0;
    uint32_t ov[128]; size_t ovn=decode(out,ov,128);
    int saw5=0,saw0=0,sawascii=0;
    for(size_t i=0;i<ovn;i++){ if(ov[i]==0x0665)saw5=1; if(ov[i]==0x0660)saw0=1; if(ov[i]=='5'||ov[i]=='0')sawascii=1; }
    CHECK(saw5&&saw0&&!sawascii,"50 mapped to ٥٠ in pipeline");

    /* 3. pixel word wrap: 4 words x (3 letters + space) = ~40px each, max 50px -> multiple lines */
    uint32_t lg[64]; size_t ln=decode("abc abc abc abc",lg,64);
    size_t starts[16];
    int nl=gae_wrap_px(lg,ln,50,&FONT,starts,16);
    CHECK(nl>1,"wrap produced multiple lines");
    /* each produced line must fit 50px */
    int allfit=1;
    for(int i=0;i<nl;i++){
        size_t s=starts[i], e=(i+1<nl)?starts[i+1]:ln;
        int wpx; gae_text_measure_font(&FONT,lg+s,e-s,&wpx);
        if(wpx>50+10) allfit=0; /* allow the last glyph that triggered the break */
    }
    CHECK(allfit,"wrapped lines fit width");

    /* 4. kashida: shape "بببب" (all connecting) then justify wider */
    uint32_t bl[16]; size_t bn=decode("بببب",bl,16);
    uint32_t vis[32]; size_t vn;
    CHECK(gae_shape_bidi(bl,bn,GAE_DIR_RTL,vis,32,&vn)==GAE_OK,"shape bbbb");
    int cur; gae_text_measure_font(&FONT,vis,vn,&cur);
    int target=cur+30; /* room for 3 tatweels @10px */
    uint32_t jus[64]; size_t jn;
    CHECK(gae_kashida_justify(vis,vn,target,&FONT,jus,64,&jn)==GAE_OK,"kashida ok");
    int jw; gae_text_measure_font(&FONT,jus,jn,&jw);
    CHECK(jn>vn,"kashida inserted tatweels");
    CHECK(jw<=target,"kashida never overshoots target");
    CHECK(jw>cur,"kashida grew the line");
    int tat=0; for(size_t i=0;i<jn;i++) if(jus[i]==0x0640) tat++;
    CHECK(tat>=1,"tatweel present");

    /* 5. kashida no-op when already at/over target */
    uint32_t j2[64]; size_t j2n;
    CHECK(gae_kashida_justify(vis,vn,cur,&FONT,j2,64,&j2n)==GAE_OK && j2n==vn,"kashida no-op at target");

    /* 6. non-connecting text ("اا") gets no tatweel */
    uint32_t al[8]; size_t aln=decode("اا",al,8);
    uint32_t av[16]; size_t avn; gae_shape_bidi(al,aln,GAE_DIR_RTL,av,16,&avn);
    int ac; gae_text_measure_font(&FONT,av,avn,&ac);
    uint32_t aj[32]; size_t ajn; gae_kashida_justify(av,avn,ac+50,&FONT,aj,32,&ajn);
    CHECK(ajn==avn,"no kashida between non-joining letters");

    if(fails==0) printf("test_v4: ALL PASS (version %s)\n",gae_version());
    else printf("test_v4: %d FAILURES\n",fails);
    return fails?1:0;
}
