/* WebAssembly bridge for the REAL Grandma Arabic Engine (freestanding wasm32,
 * no emscripten, no libc). JS writes UTF-8 into the input buffer, calls gae_run,
 * then reads visual-order UTF-8 from the output buffer. */
#include <stddef.h>
#include "gae.h"
#include "gae_ctx.h"

/* tiny freestanding libc shims the compiler may emit calls to */
void *memcpy(void *d,const void *s,size_t n){unsigned char*D=d;const unsigned char*S=s;while(n--)*D++=*S++;return d;}
void *memset(void *d,int c,size_t n){unsigned char*D=d;while(n--)*D++=(unsigned char)c;return d;}
void *memmove(void *d,const void *s,size_t n){unsigned char*D=d;const unsigned char*S=s;
    if(D<S){while(n--)*D++=*S++;}else{D+=n;S+=n;while(n--)*--D=*--S;}return d;}

static char g_in[4096];
static char g_out[8192];
static uint32_t g_cps[2048];
static gae_ctx_t g_ctx;

__attribute__((export_name("gae_in_ptr")))  char*    gae_in_ptr(void){ return g_in; }
__attribute__((export_name("gae_out_ptr"))) char*    gae_out_ptr(void){ return g_out; }
__attribute__((export_name("gae_cps_ptr"))) uint32_t*gae_cps_ptr(void){ return g_cps; }
__attribute__((export_name("gae_in_cap")))  int      gae_in_cap(void){ return (int)sizeof g_in; }

/* process: returns output byte length, or -1 on error. */
__attribute__((export_name("gae_run")))
int gae_run(int in_len,int base,int digits){
    gae_opts_t o; o.base_dir=(gae_dir_t)base; o.digits=(gae_digit_mode_t)digits;
    size_t on=0;
    int r=gae_process_utf8_opts(&g_ctx,g_in,(size_t)in_len,&o,g_out,sizeof g_out-1,&on);
    if(r) return -1;
    g_out[on]=0;
    return (int)on;
}

/* fill g_cps with the visual-order code points (for the inspector); returns count */
__attribute__((export_name("gae_run_cps")))
int gae_run_cps(int in_len,int base,int digits){
    uint32_t logical[2048]; size_t ln;
    if(gae_utf8_decode(g_in,(size_t)in_len,logical,2048,&ln)) return -1;
    if(digits) gae_map_digits(logical,ln,(gae_digit_mode_t)digits,logical,2048,&ln);
    size_t vn;
    if(gae_shape_bidi_ctx(&g_ctx,logical,ln,(gae_dir_t)base,g_cps,2048,&vn)) return -1;
    return (int)vn;
}

__attribute__((export_name("gae_version_str")))
int gae_version_str(void){ /* return major*10000+minor*100+patch */
    return GAE_VERSION_MAJOR*10000+GAE_VERSION_MINOR*100+GAE_VERSION_PATCH;
}
