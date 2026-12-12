/* v4.0: pixel word-wrap + kashida justification. Clean-room. */
#include "gae_internal.h"
#include "gae_font.h"

static int adv1(const gae_font_t *f, uint32_t cp){
    return f ? gae_font_advance(f,cp) : gae_font_advance(gae_font_for(cp),cp);
}

int gae_text_measure_font(const gae_font_t *f, const uint32_t *v, size_t n, int *w){
    if(!v||!w) return GAE_E_ARG;
    int s=0; for(size_t i=0;i<n;i++) s+=adv1(f,v[i]);
    *w=s; return GAE_OK;
}

int gae_wrap_px(const uint32_t *lg, size_t n, int max_px, const gae_font_t *f,
                size_t *starts, size_t cap){
    if(!lg||!starts||max_px<=0) return GAE_E_ARG;
    if(cap==0) return GAE_E_BUFFER;
    size_t nl=0; starts[nl++]=0;
    size_t line_start=0, last_break=(size_t)-1;
    int w=0;
    for(size_t i=0;i<n;i++){
        uint32_t cp=lg[i];
        int a=adv1(f,cp);
        if(cp==' ') last_break=i;
        if(w+a>max_px && i>line_start){
            size_t brk=(last_break!=(size_t)-1 && last_break>=line_start)? last_break+1 : i;
            if(brk<=line_start) brk=i;           /* word longer than line: hard break */
            if(nl>=cap) return GAE_E_BUFFER;
            starts[nl++]=brk; line_start=brk; last_break=(size_t)-1;
            w=0; for(size_t k=brk;k<=i;k++) w+=adv1(f,lg[k]);
        } else {
            w+=a;
        }
    }
    return (int)nl;
}

/* --- kashida eligibility over presentation forms --- */
static int connects_left(uint32_t cp){            /* has a left-side joining stroke */
    if(cp==0x0640u) return 1;                     /* tatweel */
    for(int i=0;i<GAE_LETTER_COUNT;i++){
        const gae_letter_t *L=&GAE_LETTERS[i];
        if(cp && (cp==L->ini || cp==L->med)) return 1;
    }
    return 0;
}
static int connects_right(uint32_t cp){           /* receives a join from the right */
    if(cp==0x0640u) return 1;
    for(int i=0;i<GAE_LETTER_COUNT;i++){
        const gae_letter_t *L=&GAE_LETTERS[i];
        if(cp && (cp==L->fin || cp==L->med)) return 1;
    }
    for(int i=0;i<GAE_LAMALEF_COUNT;i++)
        if(cp==GAE_LAMALEF[i].fin) return 1;      /* lam-alef final attaches on its right */
    return 0;
}
/* A join gap exists between visual[i] (left glyph) and visual[i+1] (right glyph)
 * when the left glyph extends a stroke leftward and the right glyph accepts it. */
static int gap_eligible(uint32_t left, uint32_t right){
    return connects_left(left) && connects_right(right);
}

int gae_kashida_justify(const uint32_t *v, size_t n, int target_px, const gae_font_t *f,
                        uint32_t *out, size_t cap, size_t *outn){
    if(!v||!out) return GAE_E_ARG;
    int ta=adv1(f,0x0640u);                       /* tatweel advance */
    int cur=0; for(size_t i=0;i<n;i++) cur+=adv1(f,v[i]);
    /* default: copy unchanged */
    if(ta<=0 || cur>=target_px){
        if(n>cap) return GAE_E_BUFFER;
        for(size_t i=0;i<n;i++) out[i]=v[i];
        if(outn)*outn=n; return GAE_OK;
    }
    int need=(target_px-cur)/ta;                  /* floor: never overshoot */
    /* count eligible gaps */
    size_t ng=0;
    for(size_t i=0;i+1<n;i++) if(gap_eligible(v[i],v[i+1])) ng++;
    if(need<=0 || ng==0){
        if(n>cap) return GAE_E_BUFFER;
        for(size_t i=0;i<n;i++) out[i]=v[i];
        if(outn)*outn=n; return GAE_OK;
    }
    size_t base=(size_t)need/ng, extra=(size_t)need%ng;
    size_t o=0, gi=0;
    for(size_t i=0;i<n;i++){
        if(o>=cap) return GAE_E_BUFFER;
        out[o++]=v[i];
        if(i+1<n && gap_eligible(v[i],v[i+1])){
            size_t cnt=base + (gi<extra?1:0); gi++;
            for(size_t k=0;k<cnt;k++){ if(o>=cap) return GAE_E_BUFFER; out[o++]=0x0640u; }
        }
    }
    if(outn)*outn=o; return GAE_OK;
}
