#include "gae.h"
#include <stdio.h>
#include <string.h>
static void show(const char*label,const char*in){
    char out[512]; size_t ol;
    int r=gae_process_utf8(in,strlen(in),GAE_DIR_AUTO,out,sizeof out,&ol);
    out[ol]=0;
    printf("[%s] r=%d  in=%s\n          visual=%s\n",label,r,in,out);
}
int main(void){
    printf("GAE %s\n",gae_version());
    show("basic","مرحبا");
    show("sentence","مرحبا بكم في عالم الجدة");
    show("university","جامعة النهرين – كلية هندسة المعلومات");
    show("time","موعد المحاضرة الساعة 10:30 صباحا");
    show("whatsapp","لديك 15 رسالة جديدة من WhatsApp");
    show("bluetooth","Bluetooth متصل بنسبة 85%");
    show("mixed","Hello مصطفى كيف حالك اليوم؟");
    show("lamalef","لا اله الا الله");
    /* verify forms differ by position */
    printf("is_arabic(0x645)=%d is_transparent(0x64B)=%d\n",gae_is_arabic(0x645),gae_is_transparent(0x64B));
    return 0;
}
