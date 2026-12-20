// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#ifdef MDMA_TARGET
#include "mdma_radio.h"
#endif

enum { SCAN_IDLE, SCAN_ACTIVE, SCAN_DONE, SCAN_ERROR, SCAN_LIMIT=12 };
struct network { uint8_t ssid[32],len,channel; int8_t signal; };
static struct {
    unsigned state,count,index,channel;
    uint32_t since;
    struct network list[SCAN_LIMIT];
} scan;

// Only consume beacon information elements. Never treat a broadcast name as a C string.
static void scan_beacon(const uint8_t *p,unsigned n,int8_t signal)
{
    if(n<36 || p[0]!=0x80 || (p[1]&3))return;
    struct network ap={.signal=signal,.channel=scan.channel};
    unsigned pos=36;
    while(pos<n){
        if(n-pos<2)return;
        unsigned tag=p[pos++],size=p[pos++];
        if(size>n-pos)return;
        if(tag==0){
            if(ap.len || !size || size>32 || !p[pos])return;
            ap.len=size;
            for(unsigned j=0;j<size;j++)ap.ssid[j]=p[pos+j];
        }else if(tag==3 && (size!=1 || p[pos]!=scan.channel))return;
        pos+=size;
    }
    if(!ap.len)return;
    unsigned i=0;
    for(;i<scan.count;i++){
        struct network *old=&scan.list[i];
        if(old->len!=ap.len)continue;
        unsigned j=0;
        while(j<ap.len && ap.ssid[j]==old->ssid[j])j++;
        if(j==ap.len){
            if(old->signal>=signal)return;
            break;
        }
    }
    if(i==SCAN_LIMIT){
        if(scan.list[--i].signal>=signal)return;
    }else if(i==scan.count)scan.count++;
    while(i && scan.list[i-1].signal<signal){
        scan.list[i]=scan.list[i-1];
        i--;
    }
    scan.list[i]=ap;
}

static void scan_end(unsigned state)
{
#ifdef MDMA_TARGET
    if(scan.state==SCAN_ACTIVE)radio_stop();
#endif
    scan.state=state;
}
static void scan_start(void)
{
    scan.count=scan.index=0;
#ifdef MDMA_TARGET
    if(!radio_start()){scan.state=SCAN_ERROR;return;}
#endif
    scan.state=SCAN_ACTIVE;
    scan.channel=1;
    scan.since=fm1_ms;
}

static void scan_tick(bool allowed)
{
    if(scan.state!=SCAN_ACTIVE)return;
    if(!allowed){scan_end(SCAN_IDLE);return;}
    if(fm1_ms-scan.since>=180u){
        if(scan.channel==13){scan_end(SCAN_DONE);return;}
        scan.channel++;
#ifdef MDMA_TARGET
        fm1_wifi_set_channel(scan.channel);
#endif
        scan.since=fm1_ms;
    }
#ifdef MDMA_TARGET
    for(unsigned k=0;k<4;k++){
        int32_t n=fm1_wifi_rx(radio_rx,FM1_WIFI_RX_MAX);
        if(n<0){scan_end(SCAN_ERROR);return;}
        if(n<FM1_WIFI_RXWI)return;
        const uint8_t *f=(const uint8_t *)radio_rx+4;
        unsigned len=fm1_wifi_rx_mpdu_len(f);
        if(len+FM1_WIFI_RXWI<=(unsigned)n)
            scan_beacon(f+FM1_WIFI_RXWI,len,fm1_wifi_rx_rssi(f));
    }
#endif
}
