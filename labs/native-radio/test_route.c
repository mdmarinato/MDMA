/* SPDX-License-Identifier: GPL-3.0-only */
#include "route.h"
#include <assert.h>
#include <stdio.h>
static void put16(uint8_t *p,uint16_t x){p[0]=x>>8;p[1]=x;}
static void put32(uint8_t *p,uint32_t x){p[0]=x>>24;p[1]=x>>16;p[2]=x>>8;p[3]=x;}
static void packet(uint8_t *p,uint32_t src,uint32_t dst,uint16_t sp,uint16_t dp)
{
    for(unsigned i=0;i<40;i++)p[i]=0;
    p[0]=0x45;p[9]=6;p[32]=0x50;put16(p+2,40);
    put32(p+12,src);put32(p+16,dst);put16(p+20,sp);put16(p+22,dp);
}
int main(void)
{
    RadioRoute isolated={0xc0a83201u,0xffffff00u,0xc0a832feu};
    assert(radio_isolated_peer(&isolated,0xc0a83202u));
    assert(!radio_isolated_peer(&isolated,0xc0a83302u)&&!radio_isolated_peer(&isolated,0xcb007109u));
    assert(!radio_isolated_peer(&isolated,0xc0a83200u)&&!radio_isolated_peer(&isolated,0xc0a832ffu));
    assert(!radio_isolated_peer(&isolated,isolated.local)&&!radio_isolated_peer(0,0xc0a83202u));
    assert(radio_private(0x0a000001u)&&radio_private(0xac1f0001u)&&!radio_private(0xac200001u));

    RadioRoute r={0xc0a80102,0xffffff00,0xc0a80101};
    RadioFlow f={0xcb007109,49153,443};
    assert(radio_next_hop(&r,0xc0a80105)==0xc0a80105);
    assert(radio_next_hop(&r,f.remote)==r.gateway);
    assert(!radio_next_hop(&r,0xc0a801ff));
    assert(!radio_next_hop(&r,0xc0a80100));
    assert(!radio_next_hop(&r,0xe0000001));
    assert(!radio_next_hop(&r,r.local));
    RadioRoute bad=r;bad.gateway=0;assert(!radio_next_hop(&bad,f.remote));
    bad=r;bad.mask=0xff00ff00;assert(!radio_next_hop(&bad,f.remote));
    uint8_t ip[40];packet(ip,f.remote,r.local,443,49153);
    assert(radio_classify(&r,&f,0,ip,40)==RADIO_OUTBOUND);
    assert(radio_classify(&r,0,0,ip,40)==RADIO_DROP);
    put16(ip+20,80);assert(radio_classify(&r,&f,1,ip,40)==RADIO_DROP);
    packet(ip,f.remote,r.local,443,80);
    assert(radio_classify(&r,&f,1,ip,40)==RADIO_DROP);
    packet(ip,0xc0a80105,r.local,50000,80);
    assert(radio_classify(&r,&f,1,ip,40)==RADIO_HUB);
    assert(radio_classify(&r,&f,0,ip,40)==RADIO_DROP);
    ip[6]=0x20;assert(radio_classify(&r,&f,1,ip,40)==RADIO_DROP);
    ip[6]=0;assert(radio_classify(&r,&f,1,ip,39)==RADIO_DROP);
    put16(ip+2,41);assert(radio_classify(&r,&f,1,ip,40)==RADIO_DROP);
    puts("route/demux: OK");return 0;
}
