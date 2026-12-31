/* SPDX-License-Identifier: GPL-3.0-only
 * In-memory real pinned lwIP TCP client/server, actual BearSSL encrypted
 * records and HTTP->MP3->resampling->shared mixer. No socket or RF access.
 * Server keys, anchors and synthetic test audio generated in tmp only. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "lwip/init.h"
#include "lwip/tcp.h"
#include "lwip/priv/tcp_priv.h"
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "tls_tcp_client.h"
#include "pcm_pipeline.h"
#include "anchors.h"
#include "chain.h"
#include "server_key.h"
#include "mdma_native_pcm_diag.h"
#ifdef MDMA_TEST_HUB_NATIVE
#include "mdma_hub.h"
#include "mdma_background.h"
#endif

#ifdef MDMA_NATIVE_ISOLATED_BENCH
enum { LOCAL=0xc0a83201u,REMOTE=0xc0a83202u,GATEWAY=0xc0a832feu };
#define FIXTURE_HOST "radio.fixture.test"
#define FIXTURE_PATH "/fixture.mp3"
#else
enum { LOCAL=0xc0000201u,REMOTE=0xcb007109u,GATEWAY=0xc00002feu };
#define FIXTURE_HOST "radio.fixture"
#define FIXTURE_PATH "/fixture"
#endif
#define FIXTURE_URL "https://" FIXTURE_HOST FIXTURE_PATH
#ifndef MDMA_TEST_HUB_NATIVE
uint32_t hub_random(void){return 0x12345678u;}
#endif
static RadioRoute route={LOCAL,0xffffff00u,GATEWAY};
static RadioIngest ingest;
static NativeTlsTcp client;
static RadioPipeline pipeline;
#ifndef MDMA_TEST_HUB_NATIVE
static struct netif net;
#endif
static struct tcp_pcb *listener,*server;
static struct pbuf *server_held;
static uint16_t server_at;
static br_ssl_client_context tls;
static br_x509_minimal_context validator;
static br_ssl_server_context peer;
static uint8_t client_buffer[RADIO_TLS_SESSION_CAP],server_buffer[BR_SSL_BUFSIZE_BIDI];
static unsigned rpos,wpos,routed,classified,drop,recv_holds,server_held_count;
static unsigned requests,server_sent,server_closing,server_fin,retired,retired_fill,retired_capture;
static uint8_t record_header[5];
static unsigned record_at,record_left,record_max_app;
static void observe_record(const uint8_t *p,size_t n)
{
    while(n){
        if(record_left){
            unsigned k=n<record_left?(unsigned)n:record_left;
            record_left-=k;p+=k;n-=k;continue;
        }
        record_header[record_at++]=*p++;--n;
        if(record_at==sizeof record_header){
            record_at=0;record_left=(unsigned)record_header[3]*256u+record_header[4];
            if(record_header[0]==23&&record_left>record_max_app)record_max_app=record_left;
        }
    }
}
static void assert_record_size(void)
{
#ifdef MDMA_NATIVE_FULL_RECORD_LAB
    assert(record_max_app>=16000&&record_max_app<=16384+325);
#else
    assert(record_max_app>0&&record_max_app<=4096+325);
#endif
}
static uint32_t now=1;
static struct {uint8_t bytes[576];unsigned n;} wire[256];
enum { TEST_AUDIO_BYTES=180000 };
static uint8_t response[TEST_AUDIO_BYTES+8192];
static unsigned response_n,req_at,peer_response_allow; /* 0 = unthrottled fixture */
static char request[512];
static const char expected_request[]="GET " FIXTURE_PATH " HTTP/1.1\r\nHost: " FIXTURE_HOST "\r\nConnection: close\r\nIcy-MetaData: 0\r\nAccept: audio/mpeg\r\n\r\n";
static void prepare_response(const uint8_t *audio,size_t n)
{
#ifdef MDMA_TEST_TLS_ICY
    const size_t interval=997,blocks=n/interval;
    size_t body=n+blocks+((blocks+1)/2)*16u;
    int h=snprintf((char *)response,sizeof response,"ICY 200 OK\r\nContent-Type: audio/mpeg\r\nIcy-MetaInt: 997\r\nContent-Length: %zu\r\n\r\n",body);
    assert(h>0&&(size_t)h+body<sizeof response);
    size_t in=0,out=(size_t)h;
    for(size_t block=0;block<blocks;block++){
        memcpy(response+out,audio+in,interval);in+=interval;out+=interval;
        unsigned count=(block&1u)?0:1;response[out++]=(uint8_t)count;
        if(count)for(unsigned k=0;k<16;k++)response[out++]=(uint8_t)(block+k*31u);
    }
    memcpy(response+out,audio+in,n-in);out+=n-in;
    assert(out==(size_t)h+body);response_n=(unsigned)out;
#else
    int h=snprintf((char *)response,sizeof response,"HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: %zu\r\n\r\n",n);
    assert(h>0&&(size_t)h+n<sizeof response);memcpy(response+h,audio,n);response_n=(unsigned)h+(unsigned)n;
#endif
}


uint32_t test_pcm_begin(void);
unsigned test_pcm_fill(void);
int test_pcm_write(void *,uint32_t,const uint8_t *,uint32_t);
int test_pcm_stop(uint32_t);
int test_pcm_finish(uint32_t);
int test_pcm_report(uint32_t,NativePcmReport *);
void test_pcm_mix(int32_t *,unsigned);
int test_pcm_capture(void);
int test_pcm_capture_pending(void);

#ifdef MDMA_TEST_HUB_NATIVE
uint32_t plat_ms(void){return now;}
void mdma_radio_random(uint8_t *p,uint8_t n){memset(p,27,n);}
int hub_snapshot(uint8_t *p,unsigned capacity){(void)p;(void)capacity;return 0;}
int hub_output(uint32_t ip,const uint8_t *data,uint32_t length)
{(void)ip;(void)data;(void)length;assert(!"Hub output while native owns stack");return -1;}
static int native_output(void *ctx,uint32_t ip,const uint8_t *data,uint32_t n)
{
    (void)ctx;assert(ip==REMOTE&&radio_next_hop(&route,REMOTE)==(((REMOTE^LOCAL)&route.mask)?GATEWAY:REMOTE));
    ++routed;if(drop)return 0;
    assert(wpos-rpos<256&&n<=576);
    unsigned k=wpos++%256;wire[k].n=n;memcpy(wire[k].bytes,data,n);
    uint8_t *b=wire[k].bytes;memcpy(b+12,data+16,4);memcpy(b+16,data+12,4);
    return 0;
}
static void native_open(uint16_t port)
{
    assert(!hub_active()&&!hub_native_active());
    assert(hub_native_open(LOCAL,route.mask,GATEWAY,REMOTE,port,native_output,0)==0);
    assert(hub_native_active()&&!hub_active()&&hub_open(LOCAL)<0);
#ifdef MDMA_NATIVE_ONLY_LAB
    hub_close();assert(hub_native_active()&&!hub_active());
#endif
}
static void native_close(void)
{
    hub_native_close();assert(!hub_native_active());
    rpos=wpos; /* late fake-wire packets cannot belong to new mode */
}
#else
static err_t output(struct netif *iface,struct pbuf *p,const ip4_addr_t *ip)
{
    (void)iface;assert(lwip_ntohl(ip->addr)==REMOTE&&radio_next_hop(&route,REMOTE)==(((REMOTE^LOCAL)&route.mask)?GATEWAY:REMOTE));
    ++routed;if(drop)return ERR_OK;
    assert(wpos-rpos<256&&p->tot_len<=576);
    unsigned k=wpos++%256;wire[k].n=p->tot_len;
    assert(pbuf_copy_partial(p,wire[k].bytes,p->tot_len,0)==p->tot_len);
    uint8_t *b=wire[k].bytes,tmp[4];memcpy(tmp,b+12,4);memcpy(b+12,b+16,4);memcpy(b+16,tmp,4);
    /* Outbound TLS TCP flow only; exact tuple checked on inbound reply. */
    return ERR_OK;
}
static err_t setup(struct netif *n){n->mtu=538;n->output=output;n->name[0]='t';n->name[1]='l';return ERR_OK;}
#endif
static void pump_wire(void)
{
    unsigned loops=0;
    while(rpos!=wpos){
        assert(++loops<10000);
        unsigned k=rpos++%256;uint8_t *b=wire[k].bytes;
        if(radio_be16(b+22)!=443){
            assert(radio_classify(&route,&client.wire.flow,0,b,wire[k].n)==RADIO_OUTBOUND);++classified;
        }
        else assert(radio_be16(b+20)==client.wire.flow.local_port);
#ifdef MDMA_TEST_HUB_NATIVE
        if(radio_be16(b+22)!=443){
            assert(hub_native_input(b,wire[k].n)==0);hub_drain();
        }else{
            /* Test-only peer half: inject to the same netif directly,
             * not to the native client's strict receive admission. */
            struct pbuf *p=pbuf_alloc(PBUF_RAW,(u16_t)wire[k].n,PBUF_RAM);assert(p);
            assert(pbuf_take(p,b,(u16_t)wire[k].n)==ERR_OK);
            if(ip4_input(p,netif_default)!=ERR_OK)pbuf_free(p);
        }
#else
        struct pbuf *p=pbuf_alloc(PBUF_RAW,(u16_t)wire[k].n,PBUF_RAM);assert(p);
        assert(pbuf_take(p,b,(u16_t)wire[k].n)==ERR_OK);
        if(ip4_input(p,&net)!=ERR_OK)pbuf_free(p);
#endif
    }
}
static void peer_release(void)
{
    if(server_held)pbuf_free(server_held);
    server_held=0;server_at=0;
}
static void peer_error(void *arg,err_t err){(void)arg;(void)err;server=0;peer_release();}
static err_t recv_peer(void *arg,struct tcp_pcb *pcb,struct pbuf *p,err_t err)
{
    (void)arg;assert(err==ERR_OK&&pcb==server);
    if(!p){server_fin=1;return ERR_OK;}
    if(server_held)return ERR_MEM;
    server_held=p;server_at=0;return ERR_OK;
}
static void seed(uint8_t *dst,size_t n)
{
    FILE *f=fopen("/dev/urandom","rb");assert(f&&fread(dst,1,n,f)==n);fclose(f);
}
static err_t accept_peer(void *arg,struct tcp_pcb *pcb,err_t err)
{
    (void)arg;assert(err==ERR_OK&&!server&&!server_held);
    server=pcb;tcp_recv(server,recv_peer);tcp_err(server,peer_error);
    record_at=record_left=record_max_app=0;
    uint8_t entropy[32];seed(entropy,sizeof entropy);
#ifdef MDMA_TEST_TLS_RSA
    br_ssl_server_init_full_rsa(&peer,CHAIN,CHAIN_LEN,&RSA);
    const uint16_t suites[]={BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256};
#else
    br_ssl_server_init_full_ec(&peer,CHAIN,CHAIN_LEN,BR_KEYTYPE_EC,&EC);
    const uint16_t suites[]={BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256};
#endif
    br_ssl_engine_set_versions(&peer.eng,BR_TLS12,BR_TLS12);
    br_ssl_engine_set_suites(&peer.eng,suites,1);
    br_ssl_engine_set_buffer(&peer.eng,server_buffer,sizeof server_buffer,1);
    br_ssl_engine_inject_entropy(&peer.eng,entropy,sizeof entropy);memset(entropy,0,sizeof entropy);
    assert(br_ssl_server_reset(&peer));
    return ERR_OK;
}
static void peer_abort(void)
{
    peer_release();
    if(server){struct tcp_pcb *p=server;server=0;tcp_arg(p,0);tcp_err(p,0);tcp_recv(p,0);tcp_abort(p);}
}
static void peer_service(unsigned budget)
{
    while(server&&budget--){
        unsigned st=br_ssl_engine_current_state(&peer.eng);
        if(st&BR_SSL_CLOSED){
            if(br_ssl_engine_last_error(&peer.eng)){peer_abort();return;}
            struct tcp_pcb *p=server;tcp_recv(p,0);tcp_err(p,0);tcp_arg(p,0);
            if(tcp_close(p)==ERR_OK){server=0;peer_release();}
            else{tcp_recv(p,recv_peer);tcp_err(p,peer_error);}
            return;
        }
        int progress=0;
        if(st&BR_SSL_SENDREC){
            size_t n;uint8_t *p=br_ssl_engine_sendrec_buf(&peer.eng,&n);
            if(n>480)n=480;if(n>tcp_sndbuf(server))n=tcp_sndbuf(server);
            if(n&&tcp_write(server,p,(u16_t)n,TCP_WRITE_FLAG_COPY)==ERR_OK){
                observe_record(p,n);br_ssl_engine_sendrec_ack(&peer.eng,n);tcp_output(server);progress=1;
            }
        }
        st=br_ssl_engine_current_state(&peer.eng);
        if((st&BR_SSL_RECVREC)&&server_held){
            ++server_held_count;
            size_t n;uint8_t *p=br_ssl_engine_recvrec_buf(&peer.eng,&n);
            size_t left=server_held->tot_len-server_at;if(n>left)n=left;
            if(n>137)n=137; /* deliberately fragment ciphertext delivery */
            if(n){
                assert(pbuf_copy_partial(server_held,p,(u16_t)n,server_at)==n);
                server_at+=(uint16_t)n;tcp_recved(server,(u16_t)n);
                br_ssl_engine_recvrec_ack(&peer.eng,n);progress=1;
            }
            if(server_at==server_held->tot_len)peer_release();
        }
        st=br_ssl_engine_current_state(&peer.eng);
        if(st&BR_SSL_RECVAPP){
            size_t n;uint8_t *p=br_ssl_engine_recvapp_buf(&peer.eng,&n);
            assert(!requests&&n<=sizeof request-req_at-1);
            memcpy(request+req_at,p,n);req_at+=(unsigned)n;request[req_at]=0;
            br_ssl_engine_recvapp_ack(&peer.eng,n);progress=1;
            if(req_at==sizeof expected_request-1){assert(!strcmp(request,expected_request));++requests;}
        }
        st=br_ssl_engine_current_state(&peer.eng);
        if((st&BR_SSL_SENDAPP)&&requests&&!server_closing){
            if(server_sent<response_n){
                size_t room;uint8_t *p=br_ssl_engine_sendapp_buf(&peer.eng,&room);
                size_t n=response_n-server_sent;if(n>room)n=room;
                if(peer_response_allow){
                    if(server_sent>=peer_response_allow)break;
                    if(n>peer_response_allow-server_sent)n=peer_response_allow-server_sent;
                }
#ifndef MDMA_NATIVE_FULL_RECORD_LAB
                if(n>1024)n=1024;
#endif
                memcpy(p,response+server_sent,n);server_sent+=(unsigned)n;
                br_ssl_engine_sendapp_ack(&peer.eng,n);br_ssl_engine_flush(&peer.eng,0);progress=1;
            }else if(!(st&BR_SSL_SENDREC)){
                br_ssl_engine_close(&peer.eng);server_closing=1;progress=1;
            }
        }
        if(!progress)break;
    }
}
static void retire(void *ctx,uint32_t epoch)
{
    (void)ctx;++retired;retired_fill=test_pcm_fill();retired_capture=test_pcm_capture_pending();
    rp_stop_ingest(&pipeline);assert(test_pcm_stop(epoch));
}
static uint32_t begin(uint16_t port,const char *name,uint32_t days,uint32_t seconds)
{
    assert(!server&&!server_held&&!ingest.active);
#ifdef MDMA_TEST_HUB_NATIVE
    if(!hub_native_active())native_open(port);
#endif
    req_at=requests=server_sent=server_closing=server_fin=retired=retired_fill=retired_capture=0;
    uint8_t entropy[32];seed(entropy,sizeof entropy);
    assert(radio_tls_begin(&tls,&validator,TAs,TAs_NUM,client_buffer,sizeof client_buffer,name,
                          1,days,seconds,1,entropy,sizeof entropy));memset(entropy,0,sizeof entropy);
    uint32_t pcm=test_pcm_begin();assert(pcm);
    assert(!ttc_start(&client,&ingest,&route,REMOTE,port,"other.invalid",FIXTURE_PATH,&tls.eng,pcm,retire,0,now));
    assert(ttc_start(&client,&ingest,&route,REMOTE,port,name,FIXTURE_PATH,&tls.eng,pcm,retire,0,now));
    assert(rp_begin_ingest(&pipeline,&ingest,client.wire.epoch,pcm,test_pcm_write,0));
    return pcm;
}
static void tick(void)
{
    peer_service(32);pump_wire();now+=10;
#ifdef MDMA_TEST_HUB_NATIVE
    hub_native_poll(LOCAL);
#else
    tcp_tmr();
#endif
    pump_wire();
}
static void run_audio(const char *refpath,uint32_t days,uint32_t seconds)
{
    FILE *ref=fopen(refpath,"rb");assert(ref);uint32_t pcm=begin(49153,FIXTURE_HOST,days,seconds);
    uint32_t epoch=client.wire.epoch;unsigned steps=0,total=0,full=0,blocks=0,started=0;int done=0;
    while(!done||test_pcm_fill()){
        assert(++steps<25000);
        int state=ttc_service(&client,epoch,now,8);
        assert(state!=TTC_FAILED);
        if(client.wire.held)++recv_holds;
        int audio=rp_service_ingest(&pipeline,&ingest,state==TTC_DONE,16);assert(audio!=RP_ERROR);
        blocks+=(audio==RP_BLOCKED);full+=(ingest.used==RI_CAP);
        unsigned fill=test_pcm_fill();
        if(!started&&blocks&&full)started=1;
        if(started&&(fill>=4096||audio==RP_DONE)){
            unsigned n=fill>256?256:fill;
            if(n){
                int32_t mix[512]={0};int16_t want[512];assert(fread(want,4,n,ref)==n);
                test_pcm_mix(mix,n);for(unsigned j=0;j<2*n;j++)assert(mix[j]==want[j]);total+=n;
            }
        }
        done=state==TTC_DONE&&audio==RP_DONE;
        tick();
    }
    assert(started&&blocks&&full&&recv_holds&&server_held_count&&total>100000&&fgetc(ref)==EOF&&!ferror(ref));
    assert(requests==1&&!client.wire.pcb&&!client.wire.held&&!retired);
    assert_record_size();
    printf("max actual encrypted server app record: %u bytes\n",record_max_app);
    printf("actual lwIP TCP443 -> TLS -> MP3 -> mixer: %u exact frames; %u full ingest steps, %u held ciphertext steps\n",total,full,recv_holds);
    assert(ttc_stop(&client,epoch)&&retired==1&&!test_pcm_fill());fclose(ref);(void)pcm;
    for(unsigned i=0;i<10;i++)tick();
    peer_abort();pump_wire();
#ifdef MDMA_TEST_HUB_NATIVE
    native_close();
#endif
}
static void retune(uint32_t days,uint32_t seconds)
{
    uint32_t pcm=begin(49154,FIXTURE_HOST,days,seconds),epoch=client.wire.epoch;
    unsigned loops=0;int armed=0;
    while(!client.wire.held||pipeline.state!=RP_BLOCKED||!armed||ingest.used!=RI_CAP||
          !(br_ssl_engine_current_state(&tls.eng)&BR_SSL_RECVAPP)){
        assert(++loops<10000&&ttc_service(&client,epoch,now,8)!=TTC_FAILED);
        assert(rp_service_ingest(&pipeline,&ingest,0,16)!=RP_ERROR);
        if(!armed&&test_pcm_fill()>=8192){
            int32_t out[512]={0};test_pcm_mix(out,256);assert(test_pcm_capture()&&test_pcm_capture_pending());armed=1;
        }
        tick();
    }
    now+=TTC_STALL_MS+1u;
    assert(ttc_service(&client,epoch,now,8)==TTC_ACTIVE); /* local backpressure is not stalled network */
    assert(ttc_stop(&client,epoch)&&retired==1&&retired_fill>4096&&retired_capture&&!test_pcm_fill());
    assert(!client.wire.pcb&&!client.wire.held&&!test_pcm_capture_pending()&&!ingest.active);
    pump_wire();peer_abort();pump_wire();
    uint32_t next=ri_begin(&ingest),new_pcm=test_pcm_begin();assert(next!=epoch&&new_pcm!=pcm);
    assert(ttc_service(&client,epoch,now,8)==TTC_IDLE&&ttc_stop(&client,epoch)&&retired==1);
    assert(ingest.active&&ingest.epoch==next&&test_pcm_stop(new_pcm));ri_stop(&ingest);
#ifdef MDMA_TEST_HUB_NATIVE
    native_close();
#endif
    puts("TLS TCP retune: held pbuf freed, real capture retired, new owner preserved");
}
static void wrong_host(uint32_t days,uint32_t seconds)
{
    uint32_t pcm=begin(49155,"wrong.fixture",days,seconds),epoch=client.wire.epoch;
    unsigned loops=0;
    while(client.state!=TTC_FAILED){
        assert(++loops<5000);
        ttc_service(&client,epoch,now,8);tick();
    }
    assert(client.pump.error==TLE_TLS&&client.pump.tls_error==BR_ERR_X509_BAD_SERVER_NAME);
    assert(!client.pump.handshake&&!requests&&!test_pcm_fill()&&retired==1&&!ingest.active&&!client.wire.pcb);
    assert(!test_pcm_stop(pcm));peer_abort();pump_wire();
#ifdef MDMA_TEST_HUB_NATIVE
    native_close();
#endif
    puts("TLS TCP wrong hostname: certificate rejected before HTTP request");
}
static void reset_peer(uint32_t days,uint32_t seconds)
{
    uint32_t pcm=begin(49156,FIXTURE_HOST,days,seconds),epoch=client.wire.epoch;
    unsigned loops=0;
    while(test_pcm_fill()<8192){
        assert(++loops<5000&&ttc_service(&client,epoch,now,8)!=TTC_FAILED);
        assert(rp_service_ingest(&pipeline,&ingest,0,16)!=RP_ERROR);tick();
    }
    assert(client.pump.handshake);
    peer_abort();pump_wire();
    assert(ttc_service(&client,epoch,now,8)==TTC_FAILED);
    assert(client.pump.error==TLE_TCP_RESET&&retired==1&&!test_pcm_fill()&&!client.wire.pcb&&!client.wire.held&&!ingest.active);
    assert(!test_pcm_stop(pcm));
#ifdef MDMA_TEST_HUB_NATIVE
    native_close();
#endif
    puts("TLS TCP reset: peer-abort retired actual queued audio");
}
static void timeout(uint32_t days,uint32_t seconds)
{
    drop=1;uint32_t pcm=begin(49157,FIXTURE_HOST,days,seconds),epoch=client.wire.epoch;
    assert(ttc_service(&client,epoch,now,8)==TTC_CONNECT);
    assert(ttc_service(&client,epoch,now+TTC_HANDSHAKE_MS,8)==TTC_FAILED);
    assert(client.pump.error==TLE_TIMEOUT&&!client.wire.pcb&&retired==1&&!ingest.active);
    assert(!test_pcm_stop(pcm));drop=0;
#ifdef MDMA_TEST_HUB_NATIVE
    native_close();
#endif
    puts("TLS TCP timeout: no peer, old owner retired");
}
#ifdef MDMA_NATIVE_CHAIN_RX_LAB
static void test_chain_rx(void)
{
    NativeTlsTcp candidate={0};
    struct tcp_pcb *pcb=tcp_new();assert(pcb);
    candidate.wire.pcb=pcb;
    uint8_t data[TCP_MSS],out[TCP_MSS];memset(data,0x5a,sizeof data);
    struct pbuf *first=pbuf_alloc(PBUF_RAW,TCP_MSS,PBUF_RAM);
    struct pbuf *second=pbuf_alloc(PBUF_RAW,3*TCP_MSS,PBUF_RAM);
    struct pbuf *excess=pbuf_alloc(PBUF_RAW,1,PBUF_RAM);
    assert(first&&second&&excess&&pbuf_take(first,data,sizeof data)==ERR_OK);
    memset(data,0xa5,sizeof data);
    for(unsigned offset=0;offset<3*TCP_MSS;offset+=TCP_MSS)
        assert(pbuf_take_at(second,data,sizeof data,offset)==ERR_OK);
    assert(ttc_recv(&candidate,pcb,first,ERR_OK)==ERR_OK);
    candidate.wire.offset=37; /* already consumed prefix stays consumed */
    assert(ttc_recv(&candidate,pcb,second,ERR_OK)==ERR_OK);
    assert(candidate.wire.held==first&&first->tot_len==TTC_HELD_CAP&&first->next==second&&
           candidate.wire.offset==37&&first->ref==1&&second->ref==1);
    assert(ttc_recv(&candidate,pcb,excess,ERR_OK)==ERR_MEM&&excess->ref==1&&
           first->tot_len==TTC_HELD_CAP&&!second->next);
    assert(pbuf_copy_partial(first,out,sizeof out,TCP_MSS)==sizeof out&&!memcmp(data,out,sizeof out));
    assert(pbuf_copy_partial(first,out,2,TCP_MSS-1)==2&&out[0]==0x5a&&out[1]==0xa5);
    assert(pbuf_free(excess)==1);
    nt_release(&candidate.wire);
    assert(!candidate.wire.held&&!candidate.wire.offset);
    struct pbuf *coalesced=pbuf_alloc(PBUF_RAW,TTC_HELD_CAP+1,PBUF_RAM);
    excess=pbuf_alloc(PBUF_RAW,1,PBUF_RAM);assert(coalesced&&excess);
    assert(ttc_recv(&candidate,pcb,coalesced,ERR_OK)==ERR_OK);
    assert(ttc_recv(&candidate,pcb,excess,ERR_OK)==ERR_MEM&&excess->ref==1);
    pbuf_free(excess);nt_release(&candidate.wire);
    tcp_abort(pcb);
    puts("optional RX append: exact cap, first-coalesced allowance, ordered bytes, rejected ownership, released chain");
}
#endif
int main(int argc,char **argv)
{
    assert(argc==5);
    uint32_t days,seconds;assert(sscanf(argv[3],"%u",&days)==1&&sscanf(argv[4],"%u",&seconds)==1);
    ip4_addr_t local={lwip_htonl(LOCAL)};
#ifdef MDMA_TEST_HUB_NATIVE
    native_open(49153);
    uint8_t frame[40]={0x45,0,0,40,[9]=6,[32]=0x50};
    /* Wrong tuple, fragmentation, and Hub ingress fail even before a PCB. */
    assert(hub_input(frame,40)<0&&hub_native_input(frame,40)<0);
    for(unsigned i=0;i<4;i++){frame[12+i]=(uint8_t)(REMOTE>>(24-8*i));frame[16+i]=(uint8_t)(LOCAL>>(24-8*i));}
    frame[20]=1;frame[21]=187;frame[22]=192;frame[23]=1;
    frame[6]=0x20;assert(hub_native_input(frame,40)<0);frame[6]=0;
    frame[23]=2;assert(hub_native_input(frame,40)<0);frame[23]=1;
    for(unsigned j=0;j<6;j++)assert(hub_native_input(frame,40)==0);
    assert(hub_native_input(frame,40)<0);
    hub_native_poll(0);assert(!hub_native_active()); /* lease loss clears queue */
    assert(hub_native_open(LOCAL,route.mask,0,0xcb007109u,49153,native_output,0)<0);
    native_open(49153);
#else
    lwip_init();ip4_addr_t mask={lwip_htonl(route.mask)},gateway={lwip_htonl(GATEWAY)};
    assert(netif_add(&net,&local,&mask,&gateway,0,setup,ip4_input));netif_set_default(&net);netif_set_link_up(&net);netif_set_up(&net);
#endif
#ifdef MDMA_NATIVE_CHAIN_RX_LAB
    test_chain_rx();
#endif
    listener=tcp_new();assert(listener&&tcp_bind(listener,&local,443)==ERR_OK);listener=tcp_listen(listener);assert(listener);tcp_accept(listener,accept_peer);
    FILE *f=fopen(argv[1],"rb");assert(f);static uint8_t bytes[TEST_AUDIO_BYTES];size_t n=fread(bytes,1,sizeof bytes,f);assert(n>20000&&n<sizeof bytes&&feof(f));fclose(f);
    prepare_response(bytes,n);
    run_audio(argv[2],days,seconds);retune(days,seconds);wrong_host(days,seconds);reset_peer(days,seconds);timeout(days,seconds);
    assert(routed&&classified);tcp_close(listener);
#ifdef MDMA_TEST_HUB_NATIVE
#ifdef MDMA_NATIVE_ONLY_LAB
    assert(!hub_native_active()&&!hub_active()&&hub_open(LOCAL)<0&&!hub_active());
    assert(!hub_connected()&&!hub_search_start("test")&&!hub_search_pick(0)&&
           !hub_background()&&!hub_saver_background()&&!hub_play_toggle());
    assert(!netif_is_up(netif_default));
    hub_native_close();hub_close();assert(!hub_active()&&!hub_native_active());
    puts("native-only shared netif: native TCP exclusive, strict ingress, browser unavailable");
#else
    assert(!hub_native_active()&&!hub_active()&&hub_open(LOCAL)==0&&hub_active());
    assert(!ip4_addr_get_u32(netif_ip4_netmask(netif_default))&&!ip4_addr_get_u32(netif_ip4_gw(netif_default)));
    hub_native_close();assert(hub_active());hub_close();assert(!hub_active());
    puts("shared Hub netif: native TCP exclusive, strict ingress, browser mode opens again");
#endif
#endif
}
