/* Arabic-Indic digit mapping (v4.0). Clean-room: trivial code-point remap. */
#include "gae.h"
static uint32_t map_one(uint32_t c, gae_digit_mode_t m){
    switch(m){
    case GAE_DIGITS_ARABIC_INDIC:     if(c>='0'&&c<='9') return 0x0660u+(c-'0'); break;
    case GAE_DIGITS_EXT_ARABIC_INDIC: if(c>='0'&&c<='9') return 0x06F0u+(c-'0'); break;
    case GAE_DIGITS_WESTERN:
        if(c>=0x0660u&&c<=0x0669u) return (uint32_t)'0'+(c-0x0660u);
        if(c>=0x06F0u&&c<=0x06F9u) return (uint32_t)'0'+(c-0x06F0u);
        break;
    default: break;
    }
    return c;
}
int gae_map_digits(const uint32_t *in,size_t n,gae_digit_mode_t m,
                   uint32_t *out,size_t cap,size_t *outn){
    if(!in||!out) return GAE_E_ARG;
    if(n>cap) return GAE_E_BUFFER;
    for(size_t i=0;i<n;i++) out[i]=map_one(in[i],m); /* safe to alias in==out */
    if(outn)*outn=n;
    return GAE_OK;
}
