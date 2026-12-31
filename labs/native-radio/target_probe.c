/* SPDX-License-Identifier: GPL-3.0-only
 * Compile-only target ABI probe, not a firmware image or flashable file.
 * Globals model new bytes in the existing shared POOL; no extra PCM ring. */
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "pipeline.h"
#include "dns.h"
#ifndef MDMA_WIFI_DRIVER_UNITY
#include "wifi_ip.c"
#endif
#include "link_adapter.h"
#define TARGET_PROBE_POOL __attribute__((section(".pool"),aligned(4)))
RadioIngest radio_ingest TARGET_PROBE_POOL;
RadioPipeline radio_pipeline TARGET_PROBE_POOL;
#ifdef MDMA_LINK_BUDGET_TLS
#include "tls_tcp_client.h"
NativeTlsTcp radio_secure TARGET_PROBE_POOL;
#include "station_route.h"
RadioStation radio_station TARGET_PROBE_POOL;
#define radio_tcp radio_secure.wire
#define radio_dns radio_station.dns
#define radio_link radio_station.link
#else
NativeTcp radio_tcp TARGET_PROBE_POOL;
RadioDns radio_dns TARGET_PROBE_POOL;
RadioLink radio_link TARGET_PROBE_POOL;
#endif
int probe_step(unsigned budget){return rp_service(&radio_pipeline,budget);}
int probe_begin(uint32_t epoch,RpWrite write,void *ctx)
{return rp_begin(&radio_pipeline,&radio_tcp,epoch,write,ctx);}
int probe_start(const RadioRoute *route,const char *host,uint32_t ip,uint16_t port)
{return nt_start(&radio_tcp,&radio_ingest,route,ip,port,host,"/");}
size_t probe_query(const RadioRoute *r,uint32_t server,uint16_t port,uint16_t id,uint32_t epoch,const char *name,uint8_t *p,size_t n)
{return dns_query(&radio_dns,r,server,port,id,epoch,name,p,n);}
int probe_dns(const RadioRoute *r,const uint8_t *p,size_t n,uint32_t *ip)
{return dns_ipv4_answer(&radio_dns,r,radio_dns.epoch,p,n,ip);}
int probe_link(struct wifi_ip *w,uint32_t epoch,uint32_t ms,uint8_t *out,size_t cap)
{return rl_probe(&radio_link,w,epoch,ms,out,cap);}
int probe_bind(struct wifi_ip *w,uint32_t dest,uint32_t epoch)
{return rl_bind(&radio_link,w,dest,epoch);}
int probe_arp(const struct wifi_ip *w,uint32_t epoch,uint32_t ms,const uint8_t *p,size_t n)
{return rl_arp_reply(&radio_link,w,epoch,ms,p,n);}
size_t probe_dns_send(struct wifi_ip *w,uint32_t e,uint32_t ms,const uint8_t *p,size_t n,uint8_t *f,size_t cap)
{return rl_dns_send(&radio_link,w,&radio_dns,e,ms,p,n,f,cap);}
int probe_dns_rx(const struct wifi_ip *w,uint32_t e,uint32_t ms,const uint8_t *f,size_t n,uint32_t *ip)
{return rl_dns_receive(&radio_link,w,&radio_dns,e,ms,f,n,ip);}
size_t probe_tcp_send(struct wifi_ip *w,uint32_t e,uint32_t ms,const uint8_t *p,size_t n,uint8_t *f,size_t cap)
{return rl_tcp_send(&radio_link,w,&radio_tcp.flow,e,ms,p,n,f,cap);}
const uint8_t *probe_tcp_rx(const struct wifi_ip *w,uint32_t e,uint32_t ms,const uint8_t *f,size_t n,size_t *len)
{return rl_tcp_receive(&radio_link,w,&radio_tcp.flow,e,ms,f,n,len);}
