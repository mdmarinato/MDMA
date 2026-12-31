/* SPDX-License-Identifier: GPL-3.0-only
 * In-memory IPv4 wire using same pinned lwIP as the Hub's tests.
 * Fake server shares the stack but peers use distinct address/port tuples.
 * Never connects to an external radio server. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "lwip/init.h"
#include "lwip/tcp.h"
#include "lwip/priv/tcp_priv.h"
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "pipeline.h"
enum { LOCAL=0xc0000201u, REMOTE=0xcb007109u, GATEWAY=0xc00002feu, N=20000 };
uint32_t hub_random(void){return 0x12345678u;}
static RadioRoute route={LOCAL,0xffffff00u,GATEWAY};
static RadioIngest ingest;
static NativeTcp client;
static struct netif net;
static struct tcp_pcb *server,*listener;
static unsigned rpos,wpos,received_requests,server_sent,routed,classified;
static struct {uint8_t bytes[576];unsigned n;} wire[256];
static char response[65536];
static unsigned response_n;
static err_t output(struct netif *iface,struct pbuf *p,const ip4_addr_t *ip)
{
    (void)iface;
    assert(lwip_ntohl(ip->addr)==REMOTE && radio_next_hop(&route,REMOTE)==GATEWAY);
    ++routed;
    assert(wpos-rpos<256&&p->tot_len<=576);
    unsigned k=wpos++%256;wire[k].n=p->tot_len;
    assert(pbuf_copy_partial(p,wire[k].bytes,p->tot_len,0)==p->tot_len);
    uint8_t *b=wire[k].bytes,src[4];memcpy(src,b+12,4);memcpy(b+12,b+16,4);memcpy(b+16,src,4);
    return ERR_OK;
}
static err_t setup(struct netif *n){n->mtu=538;n->output=output;n->name[0]='r';n->name[1]='d';return ERR_OK;}
static void pump(void)
{
    unsigned iterations=0;
    while(rpos!=wpos){
        assert(++iterations<10000);
        unsigned k=rpos++%256;uint8_t *b=wire[k].bytes;
        /* Port 80 is test server only. All replies to client must match the
         * authorized outbound tuple. Production must not open this server. */
        if(radio_be16(b+22)!=80){assert(radio_classify(&route,&client.flow,0,b,wire[k].n)==RADIO_OUTBOUND);++classified;}
        struct pbuf *p=pbuf_alloc(PBUF_RAW,(u16_t)wire[k].n,PBUF_RAM);assert(p);
        assert(pbuf_take(p,b,(u16_t)wire[k].n)==ERR_OK);
        if(ip4_input(p,&net)!=ERR_OK)pbuf_free(p);
    }
}
static err_t request(void *arg,struct tcp_pcb *pcb,struct pbuf *p,err_t err)
{
    (void)arg;assert(err==ERR_OK);
    if(!p)return ERR_OK;
    assert(!received_requests);
    char req[512];assert(p->tot_len<sizeof req);
    pbuf_copy_partial(p,req,p->tot_len,0);req[p->tot_len]=0;
    assert(!strcmp(req,"GET /fixture HTTP/1.1\r\nHost: example.invalid\r\nConnection: close\r\nIcy-MetaData: 0\r\nAccept: audio/mpeg\r\n\r\n"));
    ++received_requests;tcp_recved(pcb,p->tot_len);pbuf_free(p);return ERR_OK;
}
static void server_error(void *arg,err_t err){(void)arg;(void)err;server=0;}
static err_t accept_server(void *arg,struct tcp_pcb *pcb,err_t err)
{(void)arg;assert(err==ERR_OK&&!server);server=pcb;tcp_recv(pcb,request);tcp_err(pcb,server_error);return ERR_OK;}
static void send_response(void)
{
    if(!server||!received_requests)return;
    while(server_sent<response_n){
        unsigned n=response_n-server_sent;if(n>480)n=480;
        if(tcp_sndbuf(server)<n || tcp_write(server,response+server_sent,(u16_t)n,TCP_WRITE_FLAG_COPY)!=ERR_OK)break;
        server_sent+=n;
    }
    tcp_output(server);
    if(server_sent==response_n&&tcp_close(server)==ERR_OK)server=0;
}
uint32_t test_pcm_begin(void);
unsigned test_pcm_fill(void);
int test_pcm_write(void *,uint32_t,const uint8_t *,uint32_t);
int test_pcm_stop(uint32_t);
void test_pcm_mix(int32_t *,unsigned);
static RadioPipeline pipeline;
static void audio_fixture(const char *path,const char *reference)
{
    FILE *in=fopen(path,"rb"),*ref=fopen(reference,"rb");assert(in&&ref);
    char bytes[48000];
    size_t size=fread(bytes,1,sizeof bytes,in);assert(size>N&&size<sizeof bytes&&feof(in));
    fclose(in);
    int h=snprintf(response,sizeof response,"HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: %zu\r\n\r\n",size);
    assert(h>0);memcpy(response+h,bytes,size);response_n=(unsigned)h+(unsigned)size;
    received_requests=server_sent=0;
    assert(nt_start(&client,&ingest,&route,REMOTE,49155,"example.invalid","/fixture"));
    uint32_t epoch=test_pcm_begin();assert(epoch);
    assert(rp_begin(&pipeline,&client,epoch,test_pcm_write,0));
    pump();assert(received_requests);
    unsigned total=0,blocked=0,full=0,loops=0;int started=0;
    while(pipeline.state!=RP_DONE||test_pcm_fill()){
        assert(++loops<20000);
        send_response();pump();tcp_tmr();pump();
        int res=rp_service(&pipeline,16);
        assert(res!=RP_ERROR);
        blocked+=(res==RP_BLOCKED);
        full+=ingest.used==RI_CAP;
        unsigned fill=test_pcm_fill();
        /* Hold the DAC initially to saturate both queues. Then drain at
         * 256-frame granularity, allowing compressed TCP to catch up. */
        if(!started&&blocked&&full)started=1;
        if(started && (fill>=4096||res==RP_DONE)){
            unsigned n=fill>256?256:fill;
            if(n){
                int32_t out[512]={0};int16_t expected[512];
                assert(fread(expected,4,n,ref)==n);
                test_pcm_mix(out,n);
                for(unsigned j=0;j<2*n;j++)assert(out[j]==expected[j]);
                total+=n;
            }
        }
    }
    assert(started&&blocked&&full&&total>100000&&fgetc(ref)==EOF&&!ferror(ref));
    assert(client.state==NT_DONE&&!client.pcb&&!client.held);
    rp_stop(&pipeline);assert(test_pcm_stop(epoch));
    fclose(ref);
    printf("TCP -> MP3 -> resampler -> real mixer: %u exact frames; %u blocked steps, %u full ingest steps\n",total,blocked,full);
    /* Retune while the old PCM batch and TCP bytes are backpressured.
     * A stale sink rejection must not let the old pipeline clear or
     * populate the replacement owner. */
    received_requests=server_sent=0;
    assert(nt_start(&client,&ingest,&route,REMOTE,49156,"example.invalid","/fixture"));
    epoch=test_pcm_begin();assert(epoch&&rp_begin(&pipeline,&client,epoch,test_pcm_write,0));
    pump();
    loops=0;
    while(pipeline.state!=RP_BLOCKED){
        assert(++loops<2000);
        send_response();pump();tcp_tmr();pump();
        assert(rp_service(&pipeline,16)!=RP_ERROR);
    }
    assert(pipeline.count==RP_BATCH&&test_pcm_fill()>4096);
    assert(test_pcm_stop(epoch));
    uint32_t next=test_pcm_begin();assert(next&&next!=epoch&&!test_pcm_fill());
    assert(rp_service(&pipeline,16)==RP_ERROR);
    assert(!test_pcm_fill()&&!client.pcb&&!client.held&&!ingest.active);
    assert(test_pcm_stop(next));
    pump();
    puts("TCP pipeline retune: stale pending PCM rejected, replacement owner intact");
}
int main(int argc,char **argv)
{
    assert(argc==1||argc==3);
    char long_path[600];memset(long_path,'x',sizeof long_path);long_path[0]='/';long_path[sizeof long_path-1]=0;
    assert(!nt_request(&client,"example.invalid",long_path)&&!client.request_len);
    assert(!nt_request(&client,"example.invalid","/bad path")&&!client.request_len);
    assert(nt_request(&client,"example.invalid","/fixture")&&client.request_len==strlen(client.request));
    size_t base=client.request_len-8,allowed=sizeof client.request-1-base;
    long_path[allowed]=0;assert(nt_request(&client,"example.invalid",long_path)&&client.request_len==511);
    long_path[allowed]='x';long_path[allowed+1]=0;assert(!nt_request(&client,"example.invalid",long_path));
    lwip_init();
    ip4_addr_t local={lwip_htonl(LOCAL)},mask={lwip_htonl(route.mask)},gateway={lwip_htonl(GATEWAY)};
    assert(netif_add(&net,&local,&mask,&gateway,0,setup,ip4_input));netif_set_default(&net);netif_set_link_up(&net);netif_set_up(&net);
    listener=tcp_new();assert(listener&&tcp_bind(listener,&local,80)==ERR_OK);
    listener=tcp_listen(listener);assert(listener);tcp_accept(listener,accept_server);
    int h=snprintf(response,sizeof response,"HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: %u\r\n\r\n",N);
    assert(h>0);for(unsigned i=0;i<N;++i)response[h+i]=(char)(i*29u);response_n=(unsigned)h+N;
    assert(!nt_start(&client,&ingest,&route,REMOTE,49153,"bad\r\nheader","/fixture"));
    assert(nt_start(&client,&ingest,&route,REMOTE,49153,"example.invalid","/fixture"));
    pump();assert(received_requests&&client.state==NT_BODY);
    /* Fill the compressed queue before consuming so that actual TCP receive
     * window backpressure and held pbuf handling are exercised. */
    for(unsigned i=0;i<20;++i){send_response();pump();tcp_tmr();pump();}
    assert(ingest.used==RI_CAP&&client.held);
    unsigned done=0,loops=0;uint8_t buf[313];
    while(done<N||client.state!=NT_DONE){
        assert(++loops<2000&&client.state!=NT_FAILED);
        size_t n=ri_peek(&ingest,client.epoch,buf,sizeof buf);
        for(size_t i=0;i<n;i++)assert(buf[i]==(uint8_t)((done+i)*29u));
        done+=(unsigned)n;assert(ri_consume(&ingest,client.epoch,n));
        assert(nt_drain(&client)==ERR_OK);send_response();pump();tcp_tmr();pump();
    }
    assert(done==N&&routed&&classified&&!client.held&&!client.pcb);
    nt_stop(&client);assert(!ingest.active);
    received_requests=server_sent=0;
    assert(nt_start(&client,&ingest,&route,REMOTE,49154,"example.invalid","/fixture"));
    pump();assert(received_requests&&client.state==NT_BODY);
    for(unsigned i=0;i<20;++i){send_response();pump();tcp_tmr();pump();}
    assert(ingest.used==RI_CAP&&client.held);
    uint32_t replacement=ri_begin(&ingest);
    assert(replacement!=client.epoch && nt_drain(&client)==ERR_ABRT);
    assert(client.state==NT_FAILED&&!client.pcb&&!client.held&&ingest.active&&ingest.epoch==replacement&&!ingest.used);
    pump();nt_stop(&client);assert(ingest.active);
    ri_stop(&ingest);
    if(argc==3)audio_fixture(argv[1],argv[2]);
    tcp_close(listener);
    puts("raw TCP client: gateway policy, exact tuple, split response, full-window backpressure, EOF and stale-generation abort passed");
}
