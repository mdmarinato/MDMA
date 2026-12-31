/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "radio_trust.h"
typedef struct {uint32_t state;unsigned mode,reads;} Fixture;
static int fixture_word(void *ctx,uint32_t *out)
{
    Fixture *f=ctx;++f->reads;
    if(f->mode==3&&f->reads==8)return 0;
    if(f->mode==1){*out=0x12345678u;return 1;}
    uint32_t x=f->state;x^=x<<13;x^=x>>17;x^=x<<5;f->state=x;
    *out=f->mode==2?x&~1u:x;return 1;
}
static int zeroed(const void *p,size_t n)
{const uint8_t *b=p;while(n--)if(*b++)return 0;return 1;}
int main(void)
{
    RadioClock c={0};uint32_t d=0,s=0;
    assert(!rt_clock_get(&c,1,10,&d,&s));
    assert(!rt_clock_anchor(&c,0,1,740000,86398,UINT32_MAX-1000));
    assert(rt_clock_anchor(&c,1,1,740000,86398,UINT32_MAX-1000));
    assert(rt_clock_get(&c,1,999,&d,&s)&&d==740001&&s==0);
    assert(!rt_clock_get(&c,1,998,&d,&s)&&!c.valid); /* rollback */
    assert(rt_clock_anchor(&c,1,2,740000,0,10));
    assert(!rt_clock_get(&c,1,20,&d,&s)&&!c.valid); /* reboot */
    assert(rt_clock_anchor(&c,1,2,740000,0,10));
    assert(!rt_clock_get(&c,2,10+RT_MAX_AGE_MS,&d,&s)&&!c.valid);
    assert(!rt_clock_anchor(&c,1,2,740000,86400,20));
    assert(!rt_clock_anchor(&c,1,2,100,0,20));
    RadioEntropyHealth h={0},h2={0};RadioSeedMaterial a,b;
    Fixture f={0x12345678,0,0},g=f;
    memset(&a,0xff,sizeof a);
    assert(!rt_seed_material(&h,0,fixture_word,&f,&a)&&!f.reads&&zeroed(&a,sizeof a));
    assert(rt_entropy_reset(&h,1)&&rt_entropy_reset(&h2,1));
    assert(rt_seed_material(&h,1,fixture_word,&f,&a)&&rt_seed_material(&h2,1,fixture_word,&g,&b));
    assert(f.reads==RT_SEED_WORDS&&!memcmp(&a,&b,sizeof a)&&!zeroed(a.tls_seed,32));
    assert(a.dns_port>=49153&&a.tcp_port>=49153&&a.dns_port!=a.tcp_port);
    /* Independent Python hashlib reference from deterministic fixture,
     * not a cryptographic entropy claim. Test refresh new material. */
    const uint8_t want[32]={0x17,0xdd,0x2f,0x49,0x37,0xa7,0xbe,0x2a,0x56,0xdf,0x7f,0xf4,0xf9,0x44,0x67,0x21,
        0x5c,0x3c,0x29,0xd6,0xcb,0x30,0x9b,0xb3,0xb2,0xaa,0x25,0x2a,0x18,0xdd,0xba,0x2b};
    assert(!memcmp(a.tls_seed,want,sizeof want)&&a.dns_id==40668&&a.dns_port==50356&&a.tcp_port==59248);
    RadioSeedMaterial old=a;assert(rt_seed_material(&h,1,fixture_word,&f,&a)&&memcmp(&old,&a,sizeof a));
    for(unsigned mode=1;mode<=3;mode++){
        assert(rt_entropy_reset(&h,1));
        Fixture bad={0x12345678,mode,0};memset(&a,0xff,sizeof a);
        assert(!rt_seed_material(&h,1,fixture_word,&bad,&a)&&h.fault&&zeroed(&a,sizeof a));
        unsigned reads=bad.reads;
        assert(!rt_seed_material(&h,1,fixture_word,&bad,&a)&&bad.reads==reads);
        assert(!rt_entropy_reset(&h,0)&&h.fault);
    }
    puts("trusted UTC anchor: wrap/rollover/expiry/reboot; qualified entropy screen: repetition/stuck bit/latch/source failure passed");
}
