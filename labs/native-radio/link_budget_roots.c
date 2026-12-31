/* SPDX-License-Identifier: GPL-3.0-only
 * Included ONLY in a disposable target network-driver unity for exact
 * link accounting. No UI or device entrypoint calls these roots; never
 * package, flash or distribute the diagnostic ELF. */
#define MDMA_WIFI_DRIVER_UNITY 1
#ifdef MDMA_LINK_BUDGET_TLS
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "station_session.h"
static NativeStationSession lab_session __attribute__((section(".pool"),aligned(4)));
static uint8_t *lab_tx_buffer(void *ctx,size_t *cap)
{
    (void)ctx;*cap=sizeof wifi_txb-FM1_WIFI_TX_HDR-6u;
    return own_frame();
}
static int lab_tx_frame(void *ctx,size_t n)
{
    (void)ctx;
    if(!wl.on||wl.lost||!wl.ip.ip||n>sizeof wifi_txb-FM1_WIFI_TX_HDR-6u)return -1;
    memset(own_frame()+n,0,6);uint32_t before=wl.n_tx_err;
    wl_send((uint32_t)n);return wl.n_tx_err==before?0:-1;
}
static uint32_t lab_pcm_begin(void *ctx){(void)ctx;return native_radio_begin();}
static int lab_pcm_write(void *ctx,uint32_t epoch,const uint8_t *p,uint32_t n)
{(void)ctx;return native_radio_write(epoch,p,n);}
static int lab_pcm_finish(void *ctx,uint32_t epoch){(void)ctx;return native_radio_finish(epoch);}
static int lab_pcm_stop(void *ctx,uint32_t epoch){(void)ctx;return native_radio_stop(epoch);}
static unsigned lab_pcm_fill(void *ctx){(void)ctx;return write_at-read_at;}
/* External qualified inputs only. There is no existing caller on FM-1
 * providing proven frame integrity, strong entropy and verifiable UTC. */
int lab_station_begin(uint32_t association,int qualified_rx,const char *host,const char *path,
        const br_x509_trust_anchor *anchors,size_t count,int trusted_time,uint32_t days,uint32_t seconds,
        int trusted_entropy,const uint8_t *seed,size_t seed_n,uint16_t id,uint16_t dnsport,uint16_t tcpport)
{
    if(!wl.on||wl.lost||!wl.ip.ip)return 0;
    static const NativeStationOps ops={lab_tx_buffer,lab_tx_frame,lab_pcm_begin,lab_pcm_write,lab_pcm_finish,lab_pcm_stop,lab_pcm_fill,0};
    return nss_begin(&lab_session,&wl.ip,association,qualified_rx,&ops,host,path,anchors,count,
        trusted_time,days,seconds,trusted_entropy,seed,seed_n,id,dnsport,tcpport,plat_ms());
}
int lab_station_poll(uint32_t association)
{return nss_poll(&lab_session,wl.on&&!wl.lost?&wl.ip:0,association,plat_ms(),4,2);}
int lab_station_receive(uint32_t epoch,uint32_t association,const uint8_t *f,size_t n)
{return wl.on&&!wl.lost?nss_receive(&lab_session,epoch,association,plat_ms(),f,n):0;}
int lab_station_stop(uint32_t e){return nss_stop(&lab_session,e);}
#else
#include "target_probe.c"
uint32_t lab_pcm_begin(void){return native_radio_begin();}
int lab_pcm_write(void *ctx,uint32_t epoch,const uint8_t *p,uint32_t n)
{(void)ctx;return native_radio_write(epoch,p,n);}
int lab_pcm_stop(uint32_t epoch){return native_radio_stop(epoch);}
#endif
