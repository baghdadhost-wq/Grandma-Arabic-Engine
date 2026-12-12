/* Desktop simulator for GAE. The CORE engine has no OS dependency; this file is
 * the host-side shell used to visualise output on a developer machine. On real
 * hardware the same visual-order code points are handed to the font/LVGL layer. */
#include "gae.h"
#include "gae_font.h"
static const uint16_t sim_latin_r[][2]={{0x0020,0x007E},{0x00A0,0x024F}};
static const uint16_t sim_arab_r[][2]={{0x0600,0x06FF},{0xFB50,0xFDFF},{0xFE70,0xFEFF}};
static const gae_font_t SIM_LATIN={"latin",8,sim_latin_r,2,0,0};
static const gae_font_t SIM_ARAB={"arabic",12,sim_arab_r,3,0,0};
#include <stdio.h>
#include <string.h>
void gae_sim_show(const char *label,const char *logical){
    gae_font_chain_reset(); gae_font_chain_add(&SIM_ARAB); gae_font_chain_add(&SIM_LATIN);
    char vis[1024]; size_t vn = 0;  /* v4 fix: vn was read uninitialized on error */
    uint32_t v32[1024]; size_t v32n;
    int r=gae_process_utf8(logical,strlen(logical),GAE_DIR_AUTO,vis,sizeof vis - 1u,&vn); /* v4 fix: room for NUL */
    if(r!=GAE_OK) vn=0;
    vis[vn]=0;
    gae_utf8_decode(vis,vn,v32,1024,&v32n);
    int w=-1; gae_text_measure(v32,v32n,&w);
    printf("== %s ==\n", label);
    printf("  logical: %s\n", logical);
    printf("  visual : %s   (status=%d, cps=%zu, width=%dpx)\n", vis, r, v32n, w);
}
#ifdef GAE_SIM_MAIN
int main(int argc,char**argv){
    if(argc>1){ gae_sim_show("arg", argv[1]); return 0; }
    gae_sim_show("default","Hello مصطفى 85%");
    return 0;
}
#endif
