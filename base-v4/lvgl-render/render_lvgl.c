/* REAL LVGL 9.3 offscreen render of Grandma-Arabic-Engine visual-order output.
 * LVGL BiDi + Arabic shaping are OFF, so LVGL draws exactly what the engine emits,
 * via FreeType loading FreeSerif.ttf. Proves the LVGL adapter end-to-end. */
#include "lvgl/lvgl.h"
#include "lvgl/src/libs/freetype/lv_freetype.h"
#include "gae.h"
#include "gae_ctx.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <png.h>
#define W 640
#define H 360
static uint8_t fb[W*H*4];
static void flush_cb(lv_display_t*d,const lv_area_t*a,uint8_t*px){
    /* copy the flushed region into our XRGB8888 framebuffer */
    int32_t aw=a->x2-a->x1+1;
    for(int32_t y=a->y1;y<=a->y2;y++){
        memcpy(&fb[(y*W+a->x1)*4], px, (size_t)aw*4);
        px += aw*4;
    }
    lv_display_flush_ready(d);
}
static void write_png(const char*path){
    FILE*f=fopen(path,"wb"); png_structp p=png_create_write_struct(PNG_LIBPNG_VER_STRING,0,0,0);
    png_infop i=png_create_info_struct(p); png_init_io(p,f);
    png_set_IHDR(p,i,W,H,8,PNG_COLOR_TYPE_RGB,PNG_INTERLACE_NONE,PNG_COMPRESSION_TYPE_DEFAULT,PNG_FILTER_TYPE_DEFAULT);
    png_write_info(p,i);
    png_bytep row=malloc(W*3);
    for(int y=0;y<H;y++){ for(int x=0;x<W;x++){ uint8_t*q=&fb[(y*W+x)*4]; /* XRGB8888 little-endian B,G,R,X */
        row[x*3+0]=q[2]; row[x*3+1]=q[1]; row[x*3+2]=q[0]; } png_write_row(p,row); }
    free(row); png_write_end(p,i); png_destroy_write_struct(&p,&i); fclose(f);
}
static lv_font_t*FT;
static int yline=14;
static void draw_line(const char*utf8_visual,const char*label_en){
    lv_obj_t*l=lv_label_create(lv_screen_active());
    lv_obj_set_style_text_font(l,FT,0);
    lv_obj_set_style_text_color(l,lv_color_black(),0);
    lv_label_set_text(l,utf8_visual);
    lv_obj_set_pos(l,20,yline);
    lv_obj_t*t=lv_label_create(lv_screen_active());
    lv_obj_set_style_text_color(t,lv_color_hex(0x888888),0);
    lv_label_set_text(t,label_en); lv_obj_set_pos(t,430,yline);
    yline+=40;
}
int main(void){
    lv_init();
    lv_display_t*d=lv_display_create(W,H);
    static uint8_t buf[W*H*4];
    lv_display_set_buffers(d,buf,NULL,sizeof buf,LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(d,flush_cb);
    memset(fb,0xFF,sizeof fb);
    lv_obj_set_style_bg_color(lv_screen_active(),lv_color_white(),0);
    FT=lv_freetype_font_create("/usr/share/fonts/truetype/freefont/FreeSerif.ttf",
        LV_FREETYPE_FONT_RENDER_MODE_BITMAP,28,LV_FREETYPE_FONT_STYLE_NORMAL);
    if(!FT){ printf("freetype font load FAILED\n"); return 2; }
    const char* S[][2]={
      {"\xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7 \xD8\xA8\xD9\x83\xD9\x85","marhaba bikum"},
      {"\xD9\x84\xD8\xAF\xD9\x8A\xD9\x83 15 \xD8\xB1\xD8\xB3\xD8\xA7\xD9\x84\xD8\xA9 WhatsApp","15 msgs WhatsApp"},
      {"\xD8\xA7\xD9\x84\xD9\x86\xD8\xB3\xD8\xA8\xD8\xA9 85%","nisba 85%"},
      {"\xD8\xA7\xD9\x84\xD9\x86\xD8\xAA\xD9\x8A\xD8\xAC\xD8\xA9 (\xD9\x86\xD8\xA7\xD8\xAC\xD8\xAD)","natija (najih)"},
      {"\xD9\x82\xD8\xA7\xD9\x84 (OK) \xD8\xAA\xD9\x85\xD8\xA7\xD9\x85","qal (OK) tamam"},
    };
    for(size_t i=0;i<sizeof S/sizeof*S;i++){
        gae_ctx_t c; char vis[256]; size_t ol;
        int r=gae_process_utf8_ctx(&c,S[i][0],strlen(S[i][0]),GAE_DIR_AUTO,vis,sizeof vis - 1u,&ol); /* v4 fix: room for NUL */
        if(r){ printf("engine rc=%d on line %zu\n",r,i); return 3; }
        vis[ol]=0;
        draw_line(vis,S[i][1]);
    }
    lv_refr_now(d);
    write_png("/tmp/lvgl_try/lvgl_render.png");
    printf("LVGL 9.3 offscreen render written: /tmp/lvgl_try/lvgl_render.png (%dx%d)\n",W,H);
    return 0;
}
