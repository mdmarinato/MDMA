/* SPDX-License-Identifier: GPL-3.0-only */
/* Foreground-only raw lwIP service. Photos live in RAM only. */
#include "mdma_background.h"
static uint8_t picture[BG_SIZE] __attribute__((section(".pool"),aligned(4)));
static unsigned picture_active;
const uint8_t *hub_background(void){return picture_active?picture:0;}
#include "lwip/init.h"
#include "lwip/tcp.h"
#include "lwip/priv/tcp_priv.h"
#include "mdma_hub.h"
#include "page.h"
#include <string.h>

extern uint32_t plat_ms(void);
extern void mdma_radio_random(uint8_t *,uint8_t);
uint32_t hub_random(void)
{
    uint32_t value;
    mdma_radio_random((uint8_t *)&value,4);
    return value;
}

enum { HEADER_MAX=1536, BLOCK=8192, TITLE_MAX=28, CLIENTS=2 };
enum { READING, PAGE, POLL, TITLE, PCM, STOP, SNAPSHOT, BACKGROUND, INVALID };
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
static char pin[7],title[TITLE_MAX+1];
/* A login, station change or close changes the display. Streaming
 * PCM and idle browser polls leave the display alone. */
static unsigned appearance,revision;
unsigned hub_revision(void){return revision;}
void hub_theme(unsigned skin,uint16_t colour)
{
    appearance=((skin<3?skin:1u)<<16)|colour;
}

/* A station poll hands off at most six frames. Keep TCP callbacks, reply
 * generation and PCM publication out of the radio driver receive stack.
 * Use the existing lwIP heap. If it fills, TCP will retransmit the loss. */
enum { BATCH=6, MAX_IP=576 };
static struct pbuf *pending[BATCH];
static unsigned queued;
static uint8_t tx_packet[538] __attribute__((aligned(4),section(".pool")));

int hub_active(void){return listener!=0;}
int hub_connected(void){return owner!=0;}
const char *hub_code(void){return pin;}
const char *hub_title(void){return title;}
void hub_command(unsigned choice)
{
    if(!listener || choice>=HUB_COUNT)return;
    ++revision;
    permit=choice==HUB_BACKUP && owner;
    if(choice==HUB_BACKUP){
        granted=plat_ms();
        return;
    }
    command=choice;
    serial=(serial+1)&255;
    hub_audio(0,0);
    title[0]=0;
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
            if(equal(line,"POST /pcm HTTP/1.1"))kind=PCM;
            if(equal(line,"POST /stop HTTP/1.1"))kind=STOP;
            if(equal(line,"POST /background HTTP/1.1"))kind=BACKGROUND;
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
    if(kind==BACKGROUND)return !c->needed || c->needed==BG_SIZE?BACKGROUND:INVALID;
    if(kind==PCM)return c->needed==BLOCK?PCM:INVALID;
    if(kind==TITLE)return c->needed && c->needed<=TITLE_MAX?TITLE:INVALID;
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
    if(c->route==BACKGROUND){
        if(c->needed)memcpy(picture,c->body,BG_SIZE);
        picture_active=c->needed!=0;
        ++revision;
    }else if(c->route==TITLE){
        for(unsigned i=0;i<c->needed;i++){
            unsigned b=c->body[i];
            title[i]=b>=32 && b<=126?(char)b:'?';
        }
        title[c->needed]=0;
    }else if(c->route==PCM)hub_audio(c->body,c->needed);
    else if(c->route==STOP){hub_audio(0,0);title[0]=0;}
    static const char hex[]="0123456789ABCDEF";
    char msg[]="HTTP/1.1 200 OK\r\nContent-Length: 8\r\nCache-Control: no-store\r\n\r\n00000000";
    char *state=msg+sizeof msg-9;
    state[0]=hex[serial>>4];
    state[1]=hex[serial&15];
    state[2]='0'+command;
    for(unsigned i=0;i<5;i++)state[3+i]=hex[(appearance>>(16-4*i))&15];
    reset_request(c);
    if(tcp_write(pcb,msg,sizeof msg-1,TCP_WRITE_FLAG_COPY)!=ERR_OK)return finish(c,1);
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

static err_t send_ip(struct netif *iface,struct pbuf *p,const ip4_addr_t *ip)
{
    (void)iface;
    if(p->tot_len>sizeof tx_packet)return ERR_BUF;
    const uint8_t *bytes=p->payload;
    if(p->next){
        if(pbuf_copy_partial(p,tx_packet,p->tot_len,0)!=p->tot_len)return ERR_BUF;
        bytes=tx_packet;
    }
    return hub_output(lwip_ntohl(ip->addr),bytes,p->tot_len)?ERR_IF:ERR_OK;
}
static err_t setup(struct netif *iface)
{
    iface->mtu=sizeof tx_packet;
    iface->output=send_ip;
    iface->name[0]='m';iface->name[1]='d';
    return ERR_OK;
}
int hub_input(const uint8_t *ip,uint32_t length)
{
    if(!listener || !ip || queued>=BATCH || length<40 || ip[0]!=0x45 || ip[9]!=6)return -1;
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
void hub_drain(void)
{
    for(unsigned i=0;i<queued;i++)
        if(ip4_input(pending[i],&station)!=ERR_OK)pbuf_free(pending[i]);
    queued=0;
}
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
    owner=address=permit=0;
}
int hub_open(uint32_t ip)
{
    if(!ip || listener)return -1;
    if(!initialized){
        lwip_init();
        if(!netif_add(&station,0,0,0,0,setup,ip4_input))return -1;
        netif_set_default(&station);
        initialized=1;
    }
    ip4_addr_t addr={lwip_htonl(ip)};
    netif_set_ipaddr(&station,&addr);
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
    denied=serial=command=0;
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
    if(now-tick<TCP_TMR_INTERVAL)return;
    tick=now;
    tcp_tmr();
    for(unsigned i=0;i<CLIENTS;i++)
        if(clients[i].pcb && now-clients[i].seen>5000u)finish(clients+i,1);
    if(owner && now-last_ms>6000u){
        hub_audio(0,0);
        ++revision;
        owner=permit=0;
        title[0]=0;
    }
}
