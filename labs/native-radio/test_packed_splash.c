/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define MDMA_PACKED_SPLASH_LAB 1
#define MDMA_PACKED_SPLASH_REFERENCE 1
#include "mdma_splash_runs.h"
#include "mdma_splash.h"
static unsigned old_size,new_size;
static void check(const BootRun *ref,unsigned n,const uint8_t *bytes,unsigned count)
{
    BootPacked p={bytes,bytes+count,0,0,0};BootRun r;
    for(unsigned i=0;i<n;i++){
        assert(boot_next(&p,&r)&&!memcmp(&r,&ref[i],sizeof r));
    }
    assert(!boot_next(&p,&r));
    old_size+=n*sizeof *ref;new_size+=count;
}
#define CHECK(name) check(boot_##name,sizeof boot_##name/sizeof(BootRun),boot_##name##_packed,sizeof boot_##name##_packed)
int main(void)
{
    CHECK(ink);CHECK(title);CHECK(band);CHECK(credit);CHECK(motto);
    assert(new_size<old_size);
    const uint8_t bad[][6]={{255,1,35,0,0,0},{1,8,35,0,0,0},{1,1,255,0,0,0}};
    for(unsigned i=0;i<sizeof bad/sizeof *bad;i++){
        BootPacked p={bad[i],bad[i]+6,0,0,0};BootRun r;assert(!boot_next(&p,&r));
    }
    unsigned seed=123;
    for(unsigned i=0;i<50000;i++){
        uint8_t a[64];for(unsigned j=0;j<64;j++){seed=seed*1664525u+1013904223u;a[j]=(uint8_t)(seed>>24);}
        BootPacked p={a,a+(seed%64),0,0,0};BootRun r;unsigned n=0;
        while(boot_next(&p,&r)){assert(++n<=64&&r.y<240&&r.left+(r.packed&31u)+1<=240);}
    }
    printf("all five original splash run streams bit exact: %u -> %u bytes, %u saved; 50000 malformed-span tests\n",old_size,new_size,old_size-new_size);
}
