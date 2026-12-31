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
int lab_tls_attach(const RadioRoute *route,uint32_t remote,uint16_t local_port,
                   const char *host,const char *path,uint32_t pcm,uint32_t now)
{
    if(!ttc_start(&radio_secure,&radio_ingest,route,remote,local_port,host,path,
                  &tls_client.eng,pcm,lab_tls_retire,0,now))return 0;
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
