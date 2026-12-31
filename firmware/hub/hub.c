/* SPDX-License-Identifier: GPL-3.0-only */
/* Foreground-only raw lwIP service. Photos live in RAM only. */
#include "mdma_background.h"
#if defined(MDMA_NATIVE_ONLY_LAB) && !defined(MDMA_NATIVE_TCP_LAB)
#error Native-only lab requires native TCP
#endif
#ifndef MDMA_NATIVE_ONLY_LAB
static uint8_t picture[2][BG_SIZE] __attribute__((section(".pool"),aligned(4)));
static unsigned picture_active;
const uint8_t *hub_background(void){return picture_active&1u?picture[0]:0;}
const uint8_t *hub_saver_background(void){return picture_active&2u?picture[1]:0;}
#else
const uint8_t *hub_background(void){return 0;}
const uint8_t *hub_saver_background(void){return 0;}
#endif
#include "lwip/init.h"
#include "lwip/tcp.h"
#include "lwip/priv/tcp_priv.h"
#include "mdma_hub.h"
#ifndef MDMA_NATIVE_ONLY_LAB
#include "page.h"
#endif
#include <string.h>

extern uint32_t plat_ms(void);
extern void mdma_radio_random(uint8_t *,uint8_t);
uint32_t hub_random(void)
{
    uint32_t value;
    mdma_radio_random((uint8_t *)&value,4);
    return value;
}

#ifdef MDMA_NATIVE_ONLY_LAB
/* Only shared IPv4 netif and monotonic timer are retained. No HTTP
 * listener, client buffers, browser page, pictures, or browser PIN. */
static struct netif station;
static uint32_t tick;
static unsigned initialized;
#else
enum { HEADER_MAX=1536, BLOCK=8192, TITLE_MAX=28, CLIENTS=2 };
enum { READING, PAGE, POLL, TITLE, PCM, STOP, SNAPSHOT, BACKGROUND, SAVER_IMAGE, SEARCH_RESULTS, INVALID };
typedef struct {
    struct tcp_pcb *pcb;
    uint32_t seen;
    unsigned used,needed,received,route;
    char header[HEADER_MAX+1];
    uint8_t body[BLOCK] __attribute__((aligned(4)));
} Client;
static Client clients[CLIENTS] __attribute__((section(".pool")));
static struct tcp_pcb *listener;
static struct netif station;
static uint32_t address,owner,last_ms,tick,denied_at;
static unsigned permit;
static uint32_t granted;
static unsigned initialized,denied,command,serial;
#endif
#ifdef MDMA_NATIVE_TCP_LAB
static struct {
    HubNativeSend send;void *ctx;
    uint32_t local,remote;
    uint16_t local_port;
} native;
int hub_native_active(void){return native.send!=0;}
#endif
#ifndef MDMA_NATIVE_ONLY_LAB
static uint8_t paused;
static char pin[7],title[TITLE_MAX+1];
/* A login, station change or close changes the display. Streaming
 * PCM and idle browser polls leave the display alone. */
static unsigned appearance,revision;
/* Only the browser holds station URLs. Native state uses bounded ASCII
 * and one token in ordinary BSS, separate from the network/audio pool. */
static char search_query[HUB_QUERY_MAX+1],search_tab[8];
static char search_names[HUB_STATION_MAX][HUB_STATION_WIDTH+1];
static uint16_t search_id;
static uint32_t search_at;
static uint8_t search_status,search_count,search_total,search_pick,search_length;
static char search_op;
static const char hex[]="0123456789ABCDEF";

unsigned hub_search_status(void){return search_status;}
unsigned hub_search_count(void){return search_count;}
unsigned hub_search_total(void){return search_total;}
const char *hub_search_label(unsigned row){return row<search_count?search_names[row]:"";}
void hub_search_cancel(void)
{
    if(search_status || search_op)++revision;
    search_op=0;
    search_status=HUB_SEARCH_IDLE;
    search_count=search_total=0;
    search_query[0]=0;
}
int hub_search_start(const char *query)
{
    if(!listener || !owner)return 0;
    unsigned n=0,words=0;
    while(query[n]){
        unsigned ch=(uint8_t)query[n];
        if(n==HUB_QUERY_MAX || !((ch>='A' && ch<='Z') || (ch>='a' && ch<='z') ||
           (ch>='0' && ch<='9') || ch==' ' || ch=='-' || ch=='.' || ch=='\''))return 0;
        if(ch!=' ')words++;
        ++n;
    }
    if(!words)return 0;
    hub_search_cancel();
    memcpy(search_query,query,n+1);
    search_length=n;
    ++search_id;
    search_status=HUB_SEARCH_WAIT;
    search_at=plat_ms();
    search_op='S';
    ++revision;
    return 1;
}
int hub_search_pick(unsigned row)
{
    if(!listener || !owner || search_status!=HUB_SEARCH_READY || row>=search_count)return 0;
    search_pick=row;
    search_op='P';
    search_at=plat_ms();
    search_status=HUB_SEARCH_IDLE;
    search_count=search_total=0;
    hub_audio(0,0);
    title[0]=0;
    ++revision;
    return 1;
}
static void save_search_results(const uint8_t *p,unsigned n)
{
    if(search_status!=HUB_SEARCH_WAIT || (p[0]|(p[1]<<8))!=search_id)return;
    const unsigned total=p[10], count=p[11];
    if(count>HUB_STATION_MAX || n!=12+count*HUB_STATION_WIDTH ||
       (total==255?count!=0:total>30 || count!=(total>HUB_STATION_MAX?HUB_STATION_MAX:total)))return;
    for(unsigned i=2;i<10;i++)
        if(!((p[i]>='0' && p[i]<='9') || (p[i]>='A' && p[i]<='F')))return;
    memcpy(search_tab,p+2,sizeof search_tab);
    for(unsigned row=0;row<count;row++){
        char *dst=search_names[row];
        unsigned end=0;
        for(unsigned i=0;i<HUB_STATION_WIDTH;i++){
            unsigned ch=p[12+row*HUB_STATION_WIDTH+i];
            dst[i]=ch>=32 && ch<=126?(char)ch:'?';
            if(dst[i]!=' ')end=i+1;
        }
        if(!end){dst[0]='?';end=1;}
        dst[end]=0;
    }
    search_total=total==255?0:total;
    search_count=count;
    search_status=total==255?HUB_SEARCH_FAILED:HUB_SEARCH_READY;
    search_op=0;
    search_query[0]=0;
    ++revision;
}
unsigned hub_revision(void){return revision;}
void hub_theme(unsigned skin,uint16_t colour)
{
    appearance=((skin<3?skin:1u)<<16)|colour;
}
#else
unsigned hub_search_status(void){return HUB_SEARCH_IDLE;}
unsigned hub_search_count(void){return 0;}
unsigned hub_search_total(void){return 0;}
const char *hub_search_label(unsigned row){(void)row;return "";}
void hub_search_cancel(void){}
int hub_search_start(const char *q){(void)q;return 0;}
int hub_search_pick(unsigned row){(void)row;return 0;}
unsigned hub_revision(void){return 0;}
void hub_theme(unsigned skin,uint16_t colour){(void)skin;(void)colour;}
#endif

/* A station poll hands off at most six frames. Keep TCP callbacks, reply
 * generation and PCM publication out of the radio driver receive stack.
 * Use the existing lwIP heap. If it fills, TCP will retransmit the loss. */
enum { BATCH=6, MAX_IP=576 };
static struct pbuf *pending[BATCH];
static unsigned queued;
static uint8_t tx_packet[538] __attribute__((aligned(4),section(".pool")));

#ifdef MDMA_NATIVE_ONLY_LAB
int hub_active(void){return 0;}
int hub_connected(void){return 0;}
const char *hub_code(void){return "";}
const char *hub_title(void){return "";}
void hub_command(unsigned choice){(void)choice;}
int hub_paused(void){return 0;}
int hub_play_toggle(void){return 0;}
#else
int hub_active(void){return listener!=0;}
int hub_connected(void){return owner!=0;}
const char *hub_code(void){return pin;}
const char *hub_title(void){return title;}
void hub_command(unsigned choice)
{
    if(!listener || choice>=HUB_COUNT)return;
    ++revision;
    hub_search_cancel();
    permit=choice==HUB_BACKUP && owner;
    if(choice==HUB_BACKUP){
        granted=plat_ms();
        return;
    }
    paused=0;
    command=choice;
    serial=(serial+1)&255;
    hub_audio(0,0);
    title[0]=0;
}

int hub_paused(void){return paused;}
int hub_play_toggle(void)
{
    if(!listener || !owner || !title[0])return 0;
    paused=!paused;
    command=paused?'P':'R';
    serial=(serial+1)&255;
    if(paused)hub_audio(0,0);
    ++revision;
    return paused?1:2;
}

/* Parse exactly one request. Require an explicit Content-Length for PCM.
 * Chunked uploads and pipelining are outside this small protocol. */
static int equal(const char *a,const char *b)
{
    while(*a && *a==*b){a++;b++;}
    return *a==*b;
}
static const char *field(const char *p,const char *key)
{
    while(*key){
        char c=*p++;
        if(c>='A' && c<='Z')c+='a'-'A';
        if(c!=*key++)return 0;
    }
    while(*p==' ' || *p=='\t')p++;
    return p;
}
static unsigned parse(Client *c,uint32_t ip)
{
    char *line=c->header;
    unsigned kind=INVALID,has_length=0;
    const char *code=0;
    c->needed=0;
    for(unsigned i=0;i+1<c->used;i++){
        if(!c->header[i])return INVALID;
        if(c->header[i]!='\r')continue;
        if(c->header[i+1]!='\n')return INVALID;
        c->header[i]=0;
        if(!*line)break;
        const char *p;
        if(line==c->header){
            if(equal(line,"GET / HTTP/1.1"))kind=PAGE;
            if(equal(line,"POST /poll HTTP/1.1"))kind=POLL;
            if(equal(line,"POST /title HTTP/1.1"))kind=TITLE;
            if(equal(line,"POST /search-results HTTP/1.1"))kind=SEARCH_RESULTS;
            if(equal(line,"POST /pcm HTTP/1.1"))kind=PCM;
            if(equal(line,"POST /stop HTTP/1.1"))kind=STOP;
            if(equal(line,"POST /wallpaper HTTP/1.1"))kind=BACKGROUND;
            if(equal(line,"POST /saver-image HTTP/1.1"))kind=SAVER_IMAGE;
            if(equal(line,"POST /snapshot HTTP/1.1"))kind=SNAPSHOT;
        }else if((p=field(line,"content-length:"))){
            if(has_length++ || !*p)return INVALID;
            for(;*p;p++){
                if(*p<'0' || *p>'9')return INVALID;
                c->needed=c->needed*10u+(*p-'0');
                if(c->needed>BLOCK)return INVALID;
            }
        }else if((p=field(line,"x-mdma:"))){
            if(code)return INVALID;
            code=p;
        }else if(field(line,"transfer-encoding:"))return INVALID;
        line=c->header+(++i)+1;
    }
    if(kind==PAGE && !c->needed)return PAGE;
    if(kind< POLL || kind>=INVALID || (owner && owner!=ip))return INVALID;
    if(denied>=8){
        if(plat_ms()-denied_at<30000u)return INVALID;
        denied=0;
    }
    if(!code || !equal(code,pin)){
        denied_at=plat_ms();
        ++denied;
        return INVALID;
    }
    denied=0;
    if(kind==BACKGROUND || kind==SAVER_IMAGE)return !c->needed || c->needed==BG_SIZE?kind:INVALID;
    if(kind==PCM)return c->needed==BLOCK?PCM:INVALID;
    if(kind==TITLE)return c->needed && c->needed<=TITLE_MAX?TITLE:INVALID;
    if(kind==SEARCH_RESULTS)return owner && c->needed>=12 &&
        c->needed<=12+HUB_STATION_MAX*HUB_STATION_WIDTH?SEARCH_RESULTS:INVALID;
    return c->needed?INVALID:kind;
}
static void reset_request(Client *c)
{
    c->used=c->needed=c->received=c->route=0;
}
static void dropped(void *arg,err_t err)
{
    (void)err;
    ((Client *)arg)->pcb=0;
}
static err_t finish(Client *c,int abort_now)
{
    struct tcp_pcb *pcb=c->pcb;
    c->pcb=0;
    tcp_arg(pcb,0);
    tcp_err(pcb,0);
    tcp_recv(pcb,0);
    if(!abort_now && tcp_close(pcb)==ERR_OK)return ERR_OK;
    tcp_abort(pcb);
    return ERR_ABRT;
}
static err_t reply(Client *c)
{
    struct tcp_pcb *pcb=c->pcb;
    if(c->route==PAGE)
        return finish(c,tcp_write(pcb,page_response,sizeof page_response,0)!=ERR_OK);
    uint32_t ip=ip4_addr_get_u32(&pcb->remote_ip);
    if(c->route==INVALID || (owner && owner!=ip)){
        static const char denied_reply[]="HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
        return finish(c,tcp_write(pcb,denied_reply,sizeof denied_reply-1,0)!=ERR_OK);
    }
    if(!owner || c->route==TITLE || c->route==STOP)++revision;
    owner=ip;
    last_ms=plat_ms();
    if(c->route==SNAPSHOT){
        static const char blocked[]="HTTP/1.1 409 Conflict\r\nContent-Length: 0\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
        static const char header[]="HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: 4076\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
        unsigned allowed=permit && last_ms-granted<30000u;
        permit=0;
        if(!allowed || hub_snapshot(c->body,sizeof c->body)!=4076)
            return finish(c,tcp_write(pcb,blocked,sizeof blocked-1,0)!=ERR_OK);
        /* tcp_write must own a copy before the client slot can be reused. */
        int failed=tcp_write(pcb,header,sizeof header-1,TCP_WRITE_FLAG_MORE)!=ERR_OK ||
                   tcp_write(pcb,c->body,4076,TCP_WRITE_FLAG_COPY)!=ERR_OK;
        memset(c->body,0,4076);
        return finish(c,failed);
    }
    if(c->route==BACKGROUND || c->route==SAVER_IMAGE){
        unsigned slot=c->route==SAVER_IMAGE,bit=1u<<slot;
        if(c->needed){
            memcpy(picture[slot],c->body,BG_SIZE);
            picture_active|=bit;
        }else{
            memset(picture[slot],0,BG_SIZE);
            picture_active&=~bit;
        }
        ++revision;
    }else if(c->route==TITLE){
        /* A title opens a new HTTP playback, even for the same file. */
        hub_audio(0,0);
        paused=0;
        for(unsigned i=0;i<c->needed;i++){
            unsigned b=c->body[i];
            title[i]=b>=32 && b<=126?(char)b:'?';
        }
        title[c->needed]=0;
    }else if(c->route==PCM && !paused)hub_audio(c->body,c->needed);
    else if(c->route==STOP){paused=0;hub_audio(0,0);title[0]=0;}
    else if(c->route==SEARCH_RESULTS)save_search_results(c->body,c->needed);
    #define STATE_HEADER "HTTP/1.1 200 OK\r\nContent-Length: 8\r\nCache-Control: no-store\r\n"
    char msg[144]=STATE_HEADER;
    char *state=msg+sizeof(STATE_HEADER)-1;
    #undef STATE_HEADER
    if(search_op && (c->route==POLL || c->route==PCM)){
        static const char field_name[]="X-MDMA-Search: ";
        memcpy(state,field_name,sizeof field_name-1);
        state+=sizeof field_name-1;
        *state++=search_op;
        *state++=':';
        for(unsigned i=0;i<4;i++)*state++=hex[(search_id>>(12-4*i))&15u];
        *state++=':';
        if(search_op=='S'){
            unsigned len=search_length;
            memcpy(state,search_query,len);
            state+=len;
        }else{
            memcpy(state,search_tab,sizeof search_tab);
            state+=sizeof search_tab;
            *state++=':';
            *state++='0'+search_pick;
        }
        *state++='\r';*state++='\n';
    }
    *state++='\r';*state++='\n';
    state[0]=hex[serial>>4];
    state[1]=hex[serial&15];
    state[2]=command>9?command:'0'+command;
    for(unsigned i=0;i<5;i++)state[3+i]=hex[(appearance>>(16-4*i))&15];
    reset_request(c);
    if(tcp_write(pcb,msg,state+8-msg,TCP_WRITE_FLAG_COPY)!=ERR_OK)return finish(c,1);
    tcp_output(pcb);
    return ERR_OK;
}
static err_t incoming(void *arg,struct tcp_pcb *pcb,struct pbuf *packet,err_t error)
{
    Client *c=arg;
    if(!packet)return finish(c,0);
    uint16_t length=packet->tot_len;
    c->seen=plat_ms();
    for(struct pbuf *q=packet;q && c->route!=INVALID;q=q->next){
        const uint8_t *p=q->payload;
        unsigned n=q->len;
        while(n && c->route==READING){
            c->header[c->used++]=*p++;
            --n;
            if(c->used>=4 && !memcmp(c->header+c->used-4,"\r\n\r\n",4))
                c->route=parse(c,ip4_addr_get_u32(&pcb->remote_ip));
            else if(c->used==HEADER_MAX)c->route=INVALID;
        }
        if(n>c->needed-c->received){c->route=INVALID;break;}
        if(n){memcpy(c->body+c->received,p,n);c->received+=n;}
    }
    pbuf_free(packet);
    tcp_recved(pcb,length);
    if(error!=ERR_OK)return finish(c,1);
    if(c->route==INVALID || (c->route!=READING && c->received==c->needed))return reply(c);
    return ERR_OK;
}
static err_t accepted(void *arg,struct tcp_pcb *pcb,err_t err)
{
    (void)arg;
    if(err!=ERR_OK || !pcb)return ERR_MEM;
    for(unsigned i=0;i<CLIENTS;i++){
        Client *c=clients+i;
        if(c->pcb)continue;
        c->pcb=pcb;
        c->seen=plat_ms();
        reset_request(c);
        tcp_arg(pcb,c);
        tcp_recv(pcb,incoming);
        tcp_err(pcb,dropped);
        tcp_nagle_disable(pcb);
        return ERR_OK;
    }
    tcp_abort(pcb);
    return ERR_ABRT;
}

#endif /* browser listener implementation */

static err_t send_ip(struct netif *iface,struct pbuf *p,const ip4_addr_t *ip)
{
    (void)iface;
    if(p->tot_len>sizeof tx_packet)return ERR_BUF;
    const uint8_t *bytes=p->payload;
    if(p->next){
        if(pbuf_copy_partial(p,tx_packet,p->tot_len,0)!=p->tot_len)return ERR_BUF;
        bytes=tx_packet;
    }
#ifdef MDMA_NATIVE_TCP_LAB
    if(native.send)return native.send(native.ctx,lwip_ntohl(ip->addr),bytes,p->tot_len)?ERR_IF:ERR_OK;
#endif
#ifdef MDMA_NATIVE_ONLY_LAB
    return ERR_IF;
#else
    return hub_output(lwip_ntohl(ip->addr),bytes,p->tot_len)?ERR_IF:ERR_OK;
#endif
}
static err_t setup(struct netif *iface)
{
    iface->mtu=sizeof tx_packet;
    iface->output=send_ip;
    iface->name[0]='m';iface->name[1]='d';
    return ERR_OK;
}
#ifdef MDMA_NATIVE_TCP_LAB
static int queue_ip(const uint8_t *ip,uint32_t length)
{
    if(!ip || queued>=BATCH || length<40 || ip[0]!=0x45 || ip[9]!=6)return -1;
#else
int hub_input(const uint8_t *ip,uint32_t length)
{
    if(!listener || !ip || queued>=BATCH || length<40 || ip[0]!=0x45 || ip[9]!=6)return -1;
#endif
    /* The MAC can include padding beyond the IP datagram. Never copy it. */
    unsigned total=((unsigned)ip[2]<<8)|ip[3];
    unsigned tcp_header=(ip[32]>>4)*4u;
    if(total>length || total>MAX_IP || tcp_header<20 || 20+tcp_header>total)return -1;
    length=total;
    struct pbuf *p=pbuf_alloc(PBUF_RAW,(uint16_t)length,PBUF_RAM);
    if(!p)return -1;
    if(pbuf_take(p,ip,(uint16_t)length)!=ERR_OK){
        pbuf_free(p);
        return -1;
    }
    pending[queued++]=p;
    return 0;
}
#ifdef MDMA_NATIVE_TCP_LAB
int hub_input(const uint8_t *ip,uint32_t length)
{
#ifdef MDMA_NATIVE_ONLY_LAB
    (void)ip;(void)length;return -1;
#else
    return listener?queue_ip(ip,length):-1;
#endif
}
static uint32_t native_be32(const uint8_t *p)
{return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
int hub_native_input(const uint8_t *ip,uint32_t length)
{
    if(!native.send||!ip||length<40||ip[0]!=0x45||ip[9]!=6||
       (ip[6]&0xbfu)||ip[7]||native_be32(ip+12)!=native.remote||
       native_be32(ip+16)!=native.local||((unsigned)ip[20]<<8|ip[21])!=443||
       ((unsigned)ip[22]<<8|ip[23])!=native.local_port)return -1;
    return queue_ip(ip,length);
}
static int native_host(uint32_t ip,uint32_t mask)
{
    unsigned top=ip>>24;uint32_t part=ip&~mask;
    return top&&top<224&&top!=127&&(ip&0xffff0000u)!=0xa9fe0000u&&part&&part!=~mask;
}
int hub_native_open(uint32_t local,uint32_t mask,uint32_t gateway,uint32_t remote,
                    uint16_t local_port,HubNativeSend send,void *ctx)
{
    if(
#ifndef MDMA_NATIVE_ONLY_LAB
       listener||
#endif
       native.send||!send||!mask||!~mask||((~mask)&((~mask)+1u))||
       !native_host(local,mask)||local==remote||local_port<49153)return -1;
    if(!((remote^local)&mask)){
        if(!native_host(remote,mask))return -1;
    }else if(!native_host(gateway,mask)||gateway==local||((gateway^local)&mask)||
             !native_host(remote,0))return -1;
    if(!initialized){
        lwip_init();
        if(!netif_add(&station,0,0,0,0,setup,ip4_input))return -1;
        netif_set_default(&station);initialized=1;
    }
    ip4_addr_t addr={lwip_htonl(local)},netmask={lwip_htonl(mask)},gw={lwip_htonl(gateway)};
    netif_set_addr(&station,&addr,&netmask,&gw);
    netif_set_link_up(&station);netif_set_up(&station);
    native.local=local;native.remote=remote;native.local_port=local_port;native.ctx=ctx;native.send=send;
    tick=plat_ms();
    return 0;
}
void hub_native_close(void)
{
    if(!native.send)return;
    while(queued)pbuf_free(pending[--queued]);
    while(tcp_active_pcbs)tcp_abort(tcp_active_pcbs);
    while(tcp_tw_pcbs)tcp_abort(tcp_tw_pcbs);
    netif_set_down(&station);
    memset(&native,0,sizeof native);
}
void hub_native_poll(uint32_t ip)
{
    if(!native.send)return;
    if(ip!=native.local){hub_native_close();return;}
    hub_drain();
    uint32_t now=plat_ms();
    if(now-tick>=TCP_TMR_INTERVAL){tick=now;tcp_tmr();}
}
#endif
void hub_drain(void)
{
    for(unsigned i=0;i<queued;i++)
        if(ip4_input(pending[i],&station)!=ERR_OK)pbuf_free(pending[i]);
    queued=0;
}
#ifdef MDMA_NATIVE_ONLY_LAB
/* Browser actions are inert even if invoked through a stale UI event. */
void hub_close(void){}
int hub_open(uint32_t ip){(void)ip;return -1;}
void hub_poll(uint32_t ip){(void)ip;}
#else
void hub_close(void)
{
    if(!listener)return;
    while(queued)pbuf_free(pending[--queued]);
    tcp_close(listener);
    listener=0;
    ++revision;
    /* This private stack has no other users. Drop incomplete handshakes
     * and TIME_WAIT records as well as open browser connections. */
    while(tcp_active_pcbs)tcp_abort(tcp_active_pcbs);
    while(tcp_tw_pcbs)tcp_abort(tcp_tw_pcbs);
    netif_set_down(&station);
    hub_audio(0,0);
    memset(clients,0,sizeof clients);
    memset(pin,0,sizeof pin);
    title[0]=0;
    hub_search_cancel();
    owner=address=permit=paused=0;
}
int hub_open(uint32_t ip)
{
    if(!ip || listener)return -1;
#ifdef MDMA_NATIVE_TCP_LAB
    if(native.send)return -1;
#endif
    if(!initialized){
        lwip_init();
        if(!netif_add(&station,0,0,0,0,setup,ip4_input))return -1;
        netif_set_default(&station);
        initialized=1;
    }
    ip4_addr_t addr={lwip_htonl(ip)};
#ifdef MDMA_NATIVE_TCP_LAB
    ip4_addr_t zero={0};
    netif_set_addr(&station,&addr,&zero,&zero);
#else
    netif_set_ipaddr(&station,&addr);
#endif
    netif_set_link_up(&station);
    netif_set_up(&station);
    struct tcp_pcb *pcb=tcp_new();
    if(!pcb)return -1;
    if(tcp_bind(pcb,&addr,80)==ERR_OK)listener=tcp_listen(pcb);
    if(!listener){tcp_close(pcb);return -1;}
    tcp_accept(listener,accepted);
    unsigned n=hub_random()%900000u+100000u;
    for(int i=5;i>=0;i--){pin[i]='0'+n%10;n/=10;}
    ++revision;
    denied=serial=command=paused=0;
    address=ip;
    tick=last_ms=plat_ms();
    return 0;
}
void hub_poll(uint32_t ip)
{
    if(!listener)return;
    uint32_t now=plat_ms();
    if(ip!=address || now-last_ms>120000u){hub_close();return;}
    hub_drain();
    if(search_status==HUB_SEARCH_WAIT && now-search_at>15000u){
        hub_search_cancel();
        search_status=HUB_SEARCH_FAILED;
        ++revision;
    }
    if(search_op=='P' && now-search_at>6000u)search_op=0;
    if(now-tick<TCP_TMR_INTERVAL)return;
    tick=now;
    tcp_tmr();
    for(unsigned i=0;i<CLIENTS;i++)
        if(clients[i].pcb && now-clients[i].seen>5000u)finish(clients+i,1);
    if(owner && now-last_ms>6000u){
        hub_audio(0,0);
        ++revision;
        owner=permit=paused=0;
        hub_search_cancel();
        title[0]=0;
    }
}
#endif /* browser open/poll/close */
