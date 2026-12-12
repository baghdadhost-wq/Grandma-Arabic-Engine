#include "gae.h"
int gae_utf8_decode(const char *in, size_t n, uint32_t *out, size_t cap, size_t *outn){
    size_t i=0,o=0; const unsigned char*s=(const unsigned char*)in;
    while(i<n){
        uint32_t c=s[i]; size_t need; uint32_t cp;
        if(c<0x80){cp=c;need=0;}
        else if((c>>5)==0x6){cp=c&0x1F;need=1;}
        else if((c>>4)==0xE){cp=c&0x0F;need=2;}
        else if((c>>3)==0x1E){cp=c&0x07;need=3;}
        else return GAE_E_UTF8;
        if(i+need>=n+ (need?1:1) && i+need>n-1) { if(i+1+need>n) return GAE_E_UTF8; }
        for(size_t k=0;k<need;k++){ if(i+1+k>=n) return GAE_E_UTF8; unsigned char cc=s[i+1+k]; if((cc>>6)!=0x2) return GAE_E_UTF8; cp=(cp<<6)|(cc&0x3F);}
        if(o>=cap) return GAE_E_BUFFER;
        out[o++]=cp; i+=need+1;
    }
    if(outn)*outn=o; return GAE_OK;
}
int gae_utf32_encode(const uint32_t *in, size_t n, char *out, size_t cap, size_t *outn){
    size_t o=0;
    for(size_t i=0;i<n;i++){ uint32_t cp=in[i];
        if(cp<0x80){ if(o+1>cap)return GAE_E_BUFFER; out[o++]=(char)cp; }
        else if(cp<0x800){ if(o+2>cap)return GAE_E_BUFFER; out[o++]=(char)(0xC0|(cp>>6)); out[o++]=(char)(0x80|(cp&0x3F)); }
        else if(cp<0x10000){ if(o+3>cap)return GAE_E_BUFFER; out[o++]=(char)(0xE0|(cp>>12)); out[o++]=(char)(0x80|((cp>>6)&0x3F)); out[o++]=(char)(0x80|(cp&0x3F)); }
        else { if(o+4>cap)return GAE_E_BUFFER; out[o++]=(char)(0xF0|(cp>>18)); out[o++]=(char)(0x80|((cp>>12)&0x3F)); out[o++]=(char)(0x80|((cp>>6)&0x3F)); out[o++]=(char)(0x80|(cp&0x3F)); }
    }
    if(outn)*outn=o; return GAE_OK;
}
