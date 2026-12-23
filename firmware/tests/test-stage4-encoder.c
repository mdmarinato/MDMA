/* SPDX-License-Identifier: GPL-3.0-only */
/* Host matrix-frame test of the pinned Dinghy HAL. No GPIO or IRQ execution. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "fm1_input.h"

static void frame(unsigned enc,unsigned phase,unsigned count)
{
    const uint8_t *m=FM1_ENC[enc];
    fm1_in.raw[m[0]]=(fm1_in.raw[m[0]]&~(1u<<m[1]))|((phase>>1)<<m[1]);
    fm1_in.raw[m[2]]=(fm1_in.raw[m[2]]&~(1u<<m[3]))|((phase&1u)<<m[3]);
    while(count--)fm1__frame();
}
static void reset(unsigned enc,unsigned phase)
{
    memset((void *)&fm1_in,0,sizeof fm1_in);
    memset((void *)fm1_in.enc_prev,255,FM1_NENC);
    memset((void *)fm1_in.enc_last,255,FM1_NENC);
    frame(enc,phase,3);
}
static void expect(unsigned enc,int steps)
{
    for(unsigned i=0;i<FM1_NENC;i++)assert(fm1_in.enc_steps[i]==(i==enc?steps:0));
}
/* 00->01->11->10->00 is the HAL's positive direction. */
static const unsigned phase[]={0,1,3,2};
int main(void)
{
    unsigned cases=0,long_pause=0;
    for(unsigned e=0;e<FM1_NENC;e++)for(unsigned start=0;start<4;start++)
    for(int dir=-1;dir<=1;dir+=2){
        /* Fastest stable samples, then slow (30/50ms at ~1.1ms frame). */
        const unsigned waits[]={2,28,46,FM1_REST_FRAMES-1};
        for(unsigned k=0;k<sizeof waits/sizeof *waits;k++){
            reset(e,phase[start]);
            for(unsigned s=1;s<=4;s++){
                frame(e,phase[(start+4+dir*(int)s)%4],waits[k]);
                expect(e,s==4?dir:0);
            }
            expect(e,dir);
            ++cases;
        }
        reset(e,phase[start]);
        /* Single sample rejected and partial reversal cancels. */
        frame(e,phase[(start+4+dir)%4],1);frame(e,phase[start],3);expect(e,0);
        frame(e,phase[(start+4+dir)%4],3);frame(e,phase[start],3);expect(e,0);
        ++cases;
        reset(e,phase[start]);
        for(unsigned s=1;s<=8;s++)frame(e,phase[(start+8+dir*(int)s)%4],2);
        expect(e,2*dir);++cases;
        /* Characterization, NOT a physical verdict: existing rest learner
         * deliberately moves the anchor after 900 stable frames. */
        reset(e,phase[start]);
        frame(e,phase[(start+4+dir)%4],2);
        frame(e,phase[(start+4+2*dir)%4],FM1_REST_FRAMES+1);
        expect(e,0);
        assert(fm1_in.enc_rest[e]==phase[(start+4+2*dir)%4]);
        frame(e,phase[(start+4+3*dir)%4],2);frame(e,phase[start],2);
        if(fm1_in.enc_steps[e]!=dir)++long_pause;
        /* Learner then counts one cycle at its new anchor. */
        frame(e,phase[(start+4+dir)%4],2);
        frame(e,phase[(start+4+2*dir)%4],2);
        expect(e,dir);
    }
    printf("Matrix-frame tests: %u direction/phase/encoder cases passed; >=900-frame halfway pauses delayed one count in %u/56 cases (characterization).\n",cases,long_pause);
    assert(long_pause==56);
    return 0;
}
