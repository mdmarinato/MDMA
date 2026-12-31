/* SPDX-License-Identifier: GPL-3.0-only */
#include "rng_screen.h"
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t seed;unsigned reads,mode;} Fixture;
static int read_word(void *ctx,uint32_t *out)
{
    Fixture *f=ctx;++f->reads;
    if(f->mode==4&&f->reads==17)return 0;
    uint32_t x=f->seed;x^=x<<13;x^=x>>17;x^=x<<5;f->seed=x;
    if(f->mode==1)x=0;
    if(f->mode==2)x&=~1u;
    if(f->mode==3)x=f->reads&1?0x33333333u:0xccccccccu;
    *out=x;return 1;
}
int main(void)
{
    RngScreen b={0};
    assert(!rbs_begin(&b,0,64,0)&&!rbs_begin(&b,1,63,0)&&!rbs_begin(&b,1,4097,0));
    for(unsigned mode=0;mode<=4;mode++){
        Fixture f={0x8462a71d,0,mode};uint32_t now=UINT32_MAX-10;
        assert(rbs_begin(&b,12,4096,now)&&!rbs_begin(&b,12,64,now));
        assert(rbs_poll(&b,12,now,read_word,&f)==RBS_RUNNING&&f.reads==1);
        assert(rbs_poll(&b,12,now+3,read_word,&f)==RBS_RUNNING&&f.reads==1);
        while(b.report.state==RBS_RUNNING){now+=4;rbs_poll(&b,12,now,read_word,&f);}
        assert(!b.last&&!b.run);
        const RngScreenReport *r=&b.report;
        if(mode==4){assert(r->state==RBS_FAILED&&r->count==16);continue;}
        assert(r->state==RBS_DONE&&r->count==4096&&r->max_gap_ms==4&&r->elapsed_ms==4095u*4);
        unsigned total=0;for(unsigned i=0;i<16;i++)total+=r->low_nibble[i];assert(total==4096);
        if(mode==0)assert(!r->flags);
        if(mode==1)assert((r->flags&(RBS_REPEAT|RBS_BIAS|RBS_NO_TRANSITION|RBS_NIBBLES|RBS_ZERO))==31&&r->zeros==4096);
        if(mode==2)assert((r->flags&(RBS_BIAS|RBS_NO_TRANSITION))==(RBS_BIAS|RBS_NO_TRANSITION));
        if(mode==3)assert(r->flags&RBS_NIBBLES);
    }
    Fixture f={1,0,0};assert(rbs_begin(&b,14,64,100));assert(rbs_poll(&b,15,101,read_word,&f)==RBS_ABORTED&&!f.reads);
    assert(rbs_begin(&b,14,64,100));assert(rbs_poll(&b,14,100,read_word,&f)==RBS_RUNNING);rbs_abort(&b,102);
    assert(b.report.state==RBS_ABORTED&&b.report.count==1&&!b.last&&!b.run);
    puts("finite RNG diagnostic synthetic xorshift/stuck/repeat/alternating/source-error/association/cancel; not entropy qualification");
}
