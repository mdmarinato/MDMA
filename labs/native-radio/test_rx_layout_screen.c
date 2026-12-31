/* SPDX-License-Identifier: GPL-3.0-only */
#include "rx_layout_screen.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    RxLayoutScreen s={0};RxLayoutReport r;
    assert(!rxb_begin(&s,0,64,0)&&!rxb_begin(&s,1,63,0)&&!rxb_begin(&s,1,513,0));
    uint8_t fr[64]={0};fr[0]=1;fr[17]=0x40;fr[60]=0xff;fr[61]=0x81;
    assert(rxb_begin(&s,3,128,UINT32_MAX-10));
    for(unsigned i=0;i<64;i++)rxb_observe(&s,3,UINT32_MAX-10+i,fr,sizeof fr,44);
    fr[0]=2;for(unsigned i=0;i<32;i++)rxb_observe(&s,3,100+i,fr,60,44);
    for(unsigned i=0;i<16;i++)rxb_observe(&s,3,140+i,fr,63,44);
    for(unsigned i=0;i<16;i++)rxb_observe(&s,3,160+i,fr,60,100);
    rxb_report(&s,&r);
    assert(r.state==RXB_DONE&&r.observed==128&&r.eligible==64&&r.other==48&&r.malformed==16);
    assert(r.gap[1][4]==64&&r.tail_count[1]==64&&r.tail_ones[1][0]==64&&r.tail_ones[1][15]==64);
    assert(r.gap[0][0]==32&&r.gap[0][3]==16&&!r.tail_count[0]);
    assert(rxb_begin(&s,3,64,0));fr[0]=1;rxb_observe(&s,3,1,fr,64,44);rxb_report(&s,&r);
    assert(r.tail_count[1]==1&&!r.tail_ones[1][0]);rxb_service(&s,3,10000);
    assert(s.report.state==RXB_TIMEOUT);assert(rxb_begin(&s,4,64,10));rxb_service(&s,5,11);assert(s.report.state==RXB_ABORTED);
    unsigned rng=9123;
    for(unsigned j=0;j<10000;j++){
        assert(rxb_begin(&s,4,64,0));
        for(unsigned i=0;i<64;i++){
            rng=rng*1664525u+1013904223u;size_t n=rng%65;
            rng=rng*1664525u+1013904223u;size_t mpdu=rng%100;
            rxb_observe(&s,4,i,fr,n,mpdu);
        }
        assert(s.report.state==RXB_DONE&&s.report.observed==64);
    }
    puts("640000 bounded RX descriptor observations; no MPDU payload or extra DMA bytes, unknown trailer aggregate only");
}
