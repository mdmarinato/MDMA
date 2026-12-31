/* SPDX-License-Identifier: GPL-3.0-only
 * Included ONLY in a disposable target network-driver unity for exact
 * link accounting. No UI or device entrypoint calls these roots; never
 * package, flash or distribute the diagnostic ELF. */
#define MDMA_WIFI_DRIVER_UNITY 1
#include "target_probe.c"
uint32_t lab_pcm_begin(void){return native_radio_begin();}
int lab_pcm_write(void *ctx,uint32_t epoch,const uint8_t *p,uint32_t n)
{(void)ctx;return native_radio_write(epoch,p,n);}
int lab_pcm_stop(uint32_t epoch){return native_radio_stop(epoch);}
#ifdef MDMA_LINK_BUDGET_TLS
#include "tls_target_probe.c"
static void lab_tls_retire(void *ctx,uint32_t epoch)
{(void)ctx;rp_stop_ingest(&radio_pipeline);native_radio_stop(epoch);}
int lab_station_start(const struct wifi_ip *w,uint32_t e,uint32_t association,int trusted,
                      uint16_t id,uint16_t dnsport,uint16_t tcpport,const char *host)
{return sr_begin(&radio_station,w,e,association,trusted,id,dnsport,tcpport,host);}
int lab_station_poll(struct wifi_ip *w,uint32_t e,uint32_t association,uint32_t now,uint8_t *f,size_t n)
{return sr_poll(&radio_station,w,e,association,now,f,n);}
int lab_station_control(const struct wifi_ip *w,uint32_t e,uint32_t association,uint32_t now,const uint8_t *f,size_t n)
{return sr_receive_control(&radio_station,w,e,association,now,f,n);}
size_t lab_station_send(struct wifi_ip *w,uint32_t e,uint32_t association,uint32_t now,
        const uint8_t *ip,size_t n,uint8_t *f,size_t cap)
{return sr_send_tcp(&radio_station,w,e,association,now,ip,n,f,cap);}
const uint8_t *lab_station_receive(const struct wifi_ip *w,uint32_t e,uint32_t association,uint32_t now,
        const uint8_t *f,size_t n,size_t *ip_n)
{return sr_receive_tcp(&radio_station,w,e,association,now,f,n,ip_n);}
int lab_station_stop(uint32_t e){return sr_stop(&radio_station,e);}
int lab_tls_attach(const struct wifi_ip *w,uint32_t e,uint32_t association,
                   const char *path,uint32_t pcm,uint32_t now)
{
    if(!sr_ready(&radio_station,w,e,association,now))return 0;
    if(!ttc_start(&radio_secure,&radio_ingest,&radio_station.link.route,radio_station.flow.remote,
                  radio_station.flow.local_port,radio_station.dns.name,path,&tls_client.eng,
                  pcm,lab_tls_retire,0,now))return 0;
    uint32_t epoch=radio_secure.wire.epoch;
    if(!rp_begin_ingest(&radio_pipeline,&radio_ingest,epoch,pcm,lab_pcm_write,0)){
        ttc_stop(&radio_secure,epoch);return 0;
    }
    return 1;
}
int lab_tls_service(uint32_t e,uint32_t now,unsigned budget)
{return ttc_service(&radio_secure,e,now,budget);}
int lab_tls_decode(unsigned budget)
{return rp_service_ingest(&radio_pipeline,&radio_ingest,radio_secure.state==TTC_DONE,budget);}
int lab_tls_stop(uint32_t e){return ttc_stop(&radio_secure,e);}
#endif
