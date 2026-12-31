/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
typedef struct { uint8_t left,y,packed; } BootRun;
#ifdef MDMA_PACKED_SPLASH_LAB
/* Nonempty row: y, token count, then palette/width tokens. Palette zero
 * advances transparent pixels; others emit exactly the original run.
 * Trailing transparent pixels omitted. No scratch image or pool RAM. */
typedef struct {
    const uint8_t *at,*end;
    unsigned x,y,left;
} BootPacked;
static inline int boot_next(BootPacked *p,BootRun *out)
{
    while(p->at<p->end){
        if(!p->left){
            if(p->end-p->at<2)break;
            p->y=*p->at++;p->left=*p->at++;p->x=0;
            if(p->y>=240||!p->left||p->left>(unsigned)(p->end-p->at)||p->left>240)break;
        }
        unsigned token=*p->at++,width=(token&31u)+1u,color=token>>5;
        --p->left;
        if(p->x+width>240||color>6)break;
        unsigned x=p->x;p->x+=width;
        if(color){*out=(BootRun){(uint8_t)x,(uint8_t)p->y,(uint8_t)token};return 1;}
    }
    p->at=p->end;p->left=0;return 0;
}
#endif
