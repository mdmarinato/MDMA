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
#include "tls_pump.h"
RadioTlsPump lab_tls_pump TARGET_PROBE_POOL;
static void lab_tls_retire(void *ctx,uint32_t epoch)
{(void)ctx;rp_stop_ingest(&radio_pipeline);native_radio_stop(epoch);}
int lab_tls_attach(const char *host,const char *path,uint32_t pcm)
{
    if(!nt_request(&radio_tcp,host,path))return 0;
    uint32_t epoch=ri_begin(&radio_ingest);
    if(!rp_begin_ingest(&radio_pipeline,&radio_ingest,epoch,pcm,lab_pcm_write,0))return 0;
    return tlp_begin(&lab_tls_pump,&tls_client.eng,&radio_ingest,epoch,pcm,
                     (const uint8_t *)radio_tcp.request,radio_tcp.request_len,lab_tls_retire,0);
}
size_t lab_tls_feed(uint32_t e,const uint8_t *p,size_t n){return tlp_feed(&lab_tls_pump,e,p,n);}
int lab_tls_service(uint32_t e,TlsCipherWrite send,void *ctx){return tlp_service(&lab_tls_pump,e,send,ctx);}
int lab_tls_decode(unsigned budget){return rp_service_ingest(&radio_pipeline,&radio_ingest,lab_tls_pump.state==TLP_DONE,budget);}
int lab_tls_eof(uint32_t e){return tlp_transport_eof(&lab_tls_pump,e);}
int lab_tls_stop(uint32_t e){return tlp_stop(&lab_tls_pump,e);}
#endif
