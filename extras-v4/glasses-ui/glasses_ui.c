/* ============================================================================
 * Grandma Arabic Engine - simulated Even G2 glasses UI (LVGL 9.3, offscreen).
 *
 * Renders real UI screens (main menu, notifications, language settings,
 * clock/date, teleprompter with auto-scroll, mixed Arabic/English) to PNGs,
 * at the documented G2 lens geometry and a 16-shade green palette.
 *
 * All Arabic is shaped + reordered by the engine; LVGL draws it with its own
 * BiDi/shaping OFF. This is a DESKTOP SIMULATION of the lens output, NOT the
 * device: no firmware is touched. Dimensions/colours are compile-time config.
 * ==========================================================================*/
#include "lvgl/lvgl.h"
#include "lvgl/src/libs/freetype/lv_freetype.h"
#include "gae.h"
#include "gae_ctx.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <png.h>

/* ---- configurable to the documented G2 specs ---- */
#ifndef GUI_W
#define GUI_W 576          /* Even G2 lens width  (px) */
#endif
#ifndef GUI_H
#define GUI_H 288          /* Even G2 lens height (px) */
#endif
#define COL_BG   lv_color_hex(0x031a0d)
#define COL_BAR  lv_color_hex(0x0c4023)
#define FG       lv_color_hex(0x3ce07a) /* 16-shade green feel */
#define FG_DIM   lv_color_hex(0x2a9d57)
#define FONT_PATH "/usr/share/fonts/truetype/freefont/FreeSerif.ttf"

static uint8_t fb[GUI_W*GUI_H*4];
static lv_font_t *F_BIG,*F_MED,*F_SML;
static gae_ctx_t CTX;

static void flush_cb(lv_display_t*d,const lv_area_t*a,uint8_t*px){
    int32_t aw=a->x2-a->x1+1;
    for(int32_t y=a->y1;y<=a->y2;y++){ memcpy(&fb[(y*GUI_W+a->x1)*4],px,(size_t)aw*4); px+=aw*4; }
    lv_display_flush_ready(d);
}
static void write_png(const char*path){
    FILE*f=fopen(path,"wb"); if(!f){perror(path);return;}
    png_structp p=png_create_write_struct(PNG_LIBPNG_VER_STRING,0,0,0);
    png_infop i=png_create_info_struct(p); png_init_io(p,f);
    png_set_IHDR(p,i,GUI_W,GUI_H,8,PNG_COLOR_TYPE_RGB,PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT,PNG_FILTER_TYPE_DEFAULT);
    png_write_info(p,i); png_bytep row=malloc(GUI_W*3);
    for(int y=0;y<GUI_H;y++){ for(int x=0;x<GUI_W;x++){ uint8_t*q=&fb[(y*GUI_W+x)*4];
        row[x*3+0]=q[2]; row[x*3+1]=q[1]; row[x*3+2]=q[0]; } png_write_row(p,row); }
    free(row); png_write_end(p,i); png_destroy_write_struct(&p,&i); fclose(f);
}

/* shape logical Arabic (+mixed) to visual UTF-8 */
static const char* ar(const char*logical){
    static char buf[512]; size_t ol;
    if(gae_process_utf8_ctx(&CTX,logical,strlen(logical),GAE_DIR_AUTO,buf,sizeof buf,&ol)!=GAE_OK)
        return logical;
    buf[ol]=0; return buf;
}
/* an RTL-aligned Arabic label */
static lv_obj_t* labA(const char*logical,lv_font_t*f,lv_color_t c,int y){
    lv_obj_t*l=lv_label_create(lv_screen_active());
    lv_obj_set_style_text_font(l,f,0); lv_obj_set_style_text_color(l,c,0);
    lv_obj_set_width(l,GUI_W-28);
    lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_RIGHT,0);
    lv_obj_set_style_base_dir(l,LV_BASE_DIR_LTR,0);   /* already visual-order */
    lv_label_set_text(l,ar(logical));
    lv_obj_set_pos(l,14,y); return l;
}
static lv_obj_t* labL(const char*s,lv_font_t*f,lv_color_t c,int x,int y){
    lv_obj_t*l=lv_label_create(lv_screen_active());
    lv_obj_set_style_text_font(l,f,0); lv_obj_set_style_text_color(l,c,0);
    lv_label_set_text(l,s); lv_obj_set_pos(l,x,y); return l;
}
static void bar(const char*title){
    lv_obj_t*b=lv_obj_create(lv_screen_active());
    lv_obj_set_size(b,GUI_W,40); lv_obj_set_pos(b,0,0);
    lv_obj_set_style_bg_color(b,COL_BAR,0); lv_obj_set_style_border_width(b,0,0);
    lv_obj_set_style_radius(b,0,0);
    lv_obj_t*t=lv_label_create(b);
    lv_obj_set_style_text_font(t,F_MED,0); lv_obj_set_style_text_color(t,FG,0);
    lv_obj_set_width(t,GUI_W-24); lv_obj_set_style_text_align(t,LV_TEXT_ALIGN_RIGHT,0);
    lv_obj_set_style_base_dir(t,LV_BASE_DIR_LTR,0);
    lv_label_set_text(t,ar(title)); lv_obj_align(t,LV_ALIGN_LEFT_MID,12,0);
}
/* Each screen gets a FRESH display (create..render..delete) so no per-display
 * refresh state accumulates between screens. */
static uint8_t g_buf[GUI_W*GUI_H*4];
static lv_display_t* begin_screen(void){
    lv_display_t*d=lv_display_create(GUI_W,GUI_H);
    lv_display_set_buffers(d,g_buf,NULL,sizeof g_buf,LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(d,flush_cb);
    lv_display_set_default(d);
    memset(fb,0,sizeof fb);
    lv_obj_t*s=lv_screen_active();
    lv_obj_set_style_bg_color(s,COL_BG,0);
    lv_obj_set_style_bg_opa(s,LV_OPA_COVER,0);
    return d;
}
static void end_screen(lv_display_t*d,const char*name){
    lv_refr_now(d);
    char path[256]; snprintf(path,sizeof path,"%s/%s", getenv("GUI_OUT")?getenv("GUI_OUT"):".", name);
    write_png(path); printf("  %s (%dx%d)\n",path,GUI_W,GUI_H);
    lv_display_delete(d);
}

static const char* TELE[]={
    "بسم الله الرحمن الرحيم","الحمد لله رب العالمين",
    "وبه نستعين على أمور الدنيا والدين","أما بعد، أيها الإخوة الكرام",
    "فإن خير الكلام كلام الله","وخير الهدي هدي محمد عليه السلام","والعلم نور يضيء الدروب",
    "فاطلبوا العلم من المهد إلى اللحد","واعملوا لآخرتكم كأنكم تموتون غدا" };

/* Render exactly ONE screen per process: each process performs a single
 * lv_refr_now, which avoids a cross-refresh LVGL cache issue in this offscreen
 * software-render setup. argv[1] selects the screen (0..7). */
int main(int argc,char**argv){
    int which = (argc>1)? atoi(argv[1]) : 0;
    lv_init();
    F_BIG=lv_freetype_font_create(FONT_PATH,LV_FREETYPE_FONT_RENDER_MODE_BITMAP,34,0);
    F_MED=lv_freetype_font_create(FONT_PATH,LV_FREETYPE_FONT_RENDER_MODE_BITMAP,24,0);
    F_SML=lv_freetype_font_create(FONT_PATH,LV_FREETYPE_FONT_RENDER_MODE_BITMAP,18,0);
    if(!F_BIG||!F_MED||!F_SML){ printf("font load failed\n"); return 2; }
    lv_display_t*d=begin_screen();

    switch(which){
    case 0: /* clock & date */
        labL("09:41",F_BIG,FG,40,70);
        labA("السبت ١٢ كانون الأول",F_MED,FG,150);
        labA("البطارية ٨٠٪",F_SML,FG_DIM,220);
        end_screen(d,"screen_clock.png"); break;
    case 1: /* main menu */
        bar("القائمة الرئيسية");
        labA("الرسائل",F_MED,FG,64);
        labA("الملاحة",F_MED,FG,104);
        labA("المحاضرات",F_MED,FG,144);
        labA("الإعدادات",F_MED,FG,184);
        labA("الترجمة الفورية",F_MED,FG_DIM,224);
        end_screen(d,"screen_menu.png"); break;
    case 2: /* notification */
        bar("إشعار جديد");
        labA("رسالة من أحمد",F_MED,FG,70);
        labA("نراك الساعة ٧ مساء إن شاء الله",F_SML,FG,120);
        labA("لديك ٣ رسائل و ٢ مكالمات",F_SML,FG_DIM,200);
        end_screen(d,"screen_notify.png"); break;
    case 3: /* language settings */
        bar("إعدادات اللغة");
        labA("» العربية",F_MED,FG,66);
        labA("English",F_MED,FG_DIM,112);
        labA("حجم الخط: متوسط",F_SML,FG_DIM,188);
        end_screen(d,"screen_language.png"); break;
    case 4: /* mixed Arabic / English / numbers */
        bar("نص مختلط");
        labA("اجتماع Meeting الساعة 10:30",F_MED,FG,70);
        labA("مع Dr. Ahmed في Room 204",F_SML,FG,120);
        labA("الإنجاز 85% (ممتاز)",F_SML,FG,170);
        end_screen(d,"screen_mixed.png"); break;
    default: { /* 5,6,7 -> teleprompter frames 0,1,2 (auto-scroll) */
        int frame=which-5; int nlines=(int)(sizeof TELE/sizeof *TELE);
        bar("عرض المحاضرات");
        int scroll=frame*2, y=52;
        for(int i=scroll;i<nlines && y<GUI_H-24;i++){ labA(TELE[i],F_MED,(i==scroll?FG:FG_DIM),y); y+=42; }
        char nm[48]; snprintf(nm,sizeof nm,"screen_teleprompter_%d.png",frame+1);
        end_screen(d,nm); break; }
    }
    return 0;
}
