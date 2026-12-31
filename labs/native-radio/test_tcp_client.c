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
#include "tcp_client.h"
enum { LOCAL=0xc0000201u, REMOTE=0xcb007109u, GATEWAY=0xc00002feu, N=20000 };
uint32_t hub_random(void){return 0x12345678u;}
static RadioRoute route={LOCAL,0xffffff00u,GATEWAY};
static RadioIngest ingest;
static NativeTcp client;
static struct netif net;
static struct tcp_pcb *server,*listener;
static unsigned rpos,wpos,received_requests,server_sent,routed,classified;
static struct {uint8_t bytes[576];unsigned n;} wire[256];
static char response[N+256];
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
int main(void)
{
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
    tcp_close(listener);
    puts("raw TCP client: gateway policy, exact tuple, split response, full-window backpressure, EOF and stale-generation abort passed");
}
