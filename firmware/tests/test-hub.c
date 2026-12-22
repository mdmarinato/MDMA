/* SPDX-License-Identifier: GPL-3.0-only */
/* An in-memory IPv4 wire. Run both TCP endpoints through the pinned stack.
 * Swapping the addresses preserves IP and TCP pseudo-header checksums. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "lwip/tcp.h"
#include "mdma_hub.h"
#include "mdma_background.h"

enum { LOCAL=0xc0000201u, REMOTE=0xc0000202u };
static uint32_t now,start,end,blocks,resets;
static struct {uint8_t bytes[544];unsigned size;} wire[128];
static char response[14500];
static unsigned received,ready;
static struct tcp_pcb *browser;
uint32_t plat_ms(void){return now;}
void mdma_radio_random(uint8_t *p,uint8_t n){memset(p,27,n);}
static unsigned snapshots;
int hub_snapshot(uint8_t *dst,unsigned capacity)
{
    assert(capacity>=4076);
    for(unsigned i=0;i<4076;i++)dst[i]=(uint8_t)i;
    ++snapshots;
    return 4076;
}
void hub_audio(const uint8_t *data,uint32_t n)
{
    if(!n){++resets;return;}
    assert(n==8192);
    for(unsigned i=0;i<n;i++)assert(data[i]==(uint8_t)i);
    ++blocks;
}
int hub_output(uint32_t ip,const uint8_t *data,uint32_t length)
{
    assert(ip==REMOTE && end-start<128 && length<=544);
    unsigned k=end++%128;
    uint8_t *p=wire[k].bytes;
    wire[k].size=length;
    memcpy(p,data,length);
    memcpy(p+12,data+16,4);
    memcpy(p+16,data+12,4);
    return 0;
}
static void pump(void)
{
    for(unsigned i=0;i<8;i++){
        while(start!=end){
            unsigned k=start++%128;
            assert(hub_input(wire[k].bytes,wire[k].size)==0);
            if((start%6)==0 || start==end)hub_drain();
        }
        now+=80;
        hub_poll(LOCAL);
    }
}
static err_t read_reply(void *arg,struct tcp_pcb *pcb,struct pbuf *p,err_t err)
{
    (void)arg;
    assert(err==ERR_OK);
    if(!p){browser=0;return tcp_close(pcb);}
    assert(received+p->tot_len<sizeof response);
    received+=pbuf_copy_partial(p,response+received,p->tot_len,0);
    response[received]=0;
    tcp_recved(pcb,p->tot_len);
    pbuf_free(p);
    return ERR_OK;
}
static err_t connected(void *arg,struct tcp_pcb *pcb,err_t err)
{
    (void)arg;
    assert(err==ERR_OK);
    tcp_recv(pcb,read_reply);
    ready=1;
    return ERR_OK;
}
static void request(const char *text,unsigned size)
{
    received=0;
    response[0]=0;
    if(!browser){
        ip4_addr_t remote={lwip_htonl(REMOTE)};
        browser=tcp_new();
        ready=0;
        assert(browser && tcp_connect(browser,&remote,80,connected)==ERR_OK);
        pump();
        assert(ready);
    }
    assert(tcp_write(browser,text,size,TCP_WRITE_FLAG_COPY)==ERR_OK);
    tcp_output(browser);
    pump();
}
int main(void)
{
    assert(!hub_active() && hub_open(0)<0 && !hub_open(LOCAL));
    assert(hub_active() && !hub_connected() && strlen(hub_code())==6);
    const char *get="GET / HTTP/1.1\r\nHost: 192.0.2.1\r\n\r\n";
    request(get,strlen(get));
    assert(strstr(response,"200 OK") && strstr(response,"Content-Encoding: gzip") && strstr(response,"\r\n\r\n\x1f\x8b") && !browser);
    const char *bad="POST /poll HTTP/1.1\r\nX-MDMA: 000000\r\n\r\n";
    request(bad,strlen(bad));
    assert(strstr(response,"403") && !hub_connected() && !browser);
    char buf[10000];
    int n=snprintf(buf,sizeof buf,"POST /title HTTP/1.1\r\nx-mdma: %s\r\nContent-Length: 4\r\n\r\nTest",hub_code());
    request(buf,7);
    assert(!received);
    request(buf+7,n-7);
    assert(hub_connected() && !strcmp(hub_title(),"Test") && strstr(response,"200 OK"));
    assert(!hub_background());
    n=snprintf(buf,sizeof buf,"POST /wallpaper HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 3600\r\n\r\n",hub_code());
    memset(buf+n,255,BG_SIZE);
    request(buf,n+BG_SIZE);
    assert(strstr(response,"200 OK") && hub_background()[BG_SIZE-1]==255);
    uint16_t pixels[241]={0};
    background_draw(pixels,1,hub_background());
    assert(pixels[239]==0xc639 && pixels[240]==0);
    assert(!hub_saver_background());
    n=snprintf(buf,sizeof buf,"POST /saver-image HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 3600\r\n\r\n",hub_code());
    memset(buf+n,224,BG_SIZE);
    request(buf,n+BG_SIZE);
    assert(hub_background()[0]==255 && hub_saver_background()[BG_SIZE-1]==224);
    n=snprintf(buf,sizeof buf,"POST /wallpaper HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 0\r\n\r\n",hub_code());
    request(buf,n);
    assert(!hub_background() && hub_saver_background()[0]==224);
    n=snprintf(buf,sizeof buf,"POST /saver-image HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 0\r\n\r\n",hub_code());
    request(buf,n);
    assert(!hub_background() && !hub_saver_background());
    n=snprintf(buf,sizeof buf,"POST /snapshot HTTP/1.1\r\nX-MDMA: %s\r\n\r\n",hub_code());
    request(buf,n);
    assert(!snapshots && strstr(response,"409") && !browser);
    hub_command(HUB_BACKUP);
    const char *wrong="POST /snapshot HTTP/1.1\r\nX-MDMA: 000000\r\n\r\n";
    request(wrong,strlen(wrong));
    assert(!snapshots && strstr(response,"403") && !browser);
    request(buf,n);
    assert(snapshots==1 && !browser && strstr(response,"200 OK"));
    char *body=strstr(response,"\r\n\r\n")+4;
    assert(received==(unsigned)(body-response)+4076);
    for(unsigned i=0;i<4076;i++)assert((uint8_t)body[i]==(uint8_t)i);
    request(buf,n);
    assert(snapshots==1 && strstr(response,"409"));
    hub_command(HUB_BACKUP);
    now+=30001;
    request(buf,n);
    assert(snapshots==1 && strstr(response,"409"));
    n=snprintf(buf,sizeof buf,"POST /title HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 4\r\n\r\nTest",hub_code());
    request(buf,n);
    assert(!hub_search_start("BAD\r\nHEADER") && !hub_search_start("   "));
    assert(hub_search_start("SOMA FM") && hub_search_status()==HUB_SEARCH_WAIT);
    assert(!strcmp(hub_title(),"Test"));
    n=snprintf(buf,sizeof buf,"POST /poll HTTP/1.1\r\nX-MDMA: %s\r\n\r\n",hub_code());
    request(buf,n);
    assert(strstr(response,"X-MDMA-Search: S:0001:SOMA FM\r\n"));
    char *searchbody=strstr(response,"\r\n\r\n")+4;
    assert(strlen(searchbody)==8);
    n=snprintf(buf,sizeof buf,"POST /search-results HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 144\r\n\r\n",hub_code());
    memset(buf+n,' ',144);
    buf[n]=2;buf[n+1]=0;
    memcpy(buf+n+2,"A1B2C3D4",8);
    buf[n+10]=12;buf[n+11]=6;
    memcpy(buf+n+12,"Groove Salad",12);
    request(buf,n+144);
    assert(hub_search_status()==HUB_SEARCH_WAIT && hub_search_count()==0);
    buf[n]=1;
    request(buf,n+144);
    assert(hub_search_status()==HUB_SEARCH_READY && hub_search_total()==12 && hub_search_count()==6);
    assert(!strcmp(hub_search_label(0),"Groove Salad") && !strcmp(hub_search_label(30),""));
    assert(!hub_search_pick(6) && hub_search_pick(0));
    n=snprintf(buf,sizeof buf,"POST /poll HTTP/1.1\r\nX-MDMA: %s\r\n\r\n",hub_code());
    request(buf,n);
    assert(strstr(response,"X-MDMA-Search: P:0001:A1B2C3D4:0\r\n"));
    hub_search_cancel();
    request(buf,n);
    assert(!strstr(response,"X-MDMA-Search") && hub_search_status()==HUB_SEARCH_IDLE);
    assert(hub_search_start("EMPTY"));
    n=snprintf(buf,sizeof buf,"POST /search-results HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 12\r\n\r\n",hub_code());
    memcpy(buf+n,(uint8_t[]){2,0,'0','0','0','0','1','2','A','C',0,0},12);
    request(buf,n+12);
    assert(hub_search_status()==HUB_SEARCH_READY && !hub_search_total());
    assert(hub_search_start("ERROR"));
    buf[n]=3;buf[n+10]=255;
    request(buf,n+12);
    assert(hub_search_status()==HUB_SEARCH_FAILED && !hub_search_total());
    unsigned visible=hub_revision();
    hub_command(HUB_FIP);
    assert(hub_revision()!=visible);
    visible=hub_revision();
    hub_theme(1,0x47f5);
    n=snprintf(buf,sizeof buf,"POST /pcm HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 8192\r\n\r\n",hub_code());
    for(unsigned i=0;i<8192;i++)buf[n+i]=(char)i;
    for(unsigned i=0;i<2048;i++){
        if(i==1024)hub_theme(2,0xFFA9);
        request(buf,n+8192);
        assert(hub_revision()==visible);
        assert(strstr(response,i<1024?"\r\n\r\n012147F5":"\r\n\r\n0122FFA9") && blocks==i+1);
    }
    assert(!hub_play_toggle()); /* No source title yet. */
    n=snprintf(buf,sizeof buf,"POST /title HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 3\r\n\r\nFIP",hub_code());
    request(buf,n);
    assert(hub_play_toggle()==1 && hub_paused() && !strcmp(hub_title(),"FIP"));
    n=snprintf(buf,sizeof buf,"POST /pcm HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 8192\r\n\r\n",hub_code());
    for(unsigned i=0;i<8192;i++)buf[n+i]=(char)i;
    request(buf,n+8192);
    assert(strstr(response,"\r\n\r\n02P2FFA9") && blocks==2048);
    assert(hub_play_toggle()==2 && !hub_paused() && !strcmp(hub_title(),"FIP"));
    request(buf,n+8192);
    assert(strstr(response,"\r\n\r\n03R2FFA9") && blocks==2049);
    /* Restarting the same title discards old HTTP PCM. Authentication and
     * the reset must both be settled before a new block can arrive. */
    const unsigned before=resets;
    n=snprintf(buf,sizeof buf,"POST /title HTTP/1.1\r\nX-MDMA: 000000\r\nContent-Length: 3\r\n\r\nFIP");
    request(buf,n);
    assert(strstr(response,"403") && resets==before && blocks==2049);
    n=snprintf(buf,sizeof buf,"POST /title HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 3\r\n\r\nFIP",hub_code());
    request(buf,n);
    assert(strstr(response,"200 OK") && resets==before+1 && blocks==2049);
    assert(!hub_paused() && !strcmp(hub_title(),"FIP"));
    n=snprintf(buf,sizeof buf,"POST /pcm HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 8192\r\n\r\n",hub_code());
    for(unsigned i=0;i<8192;i++)buf[n+i]=(char)i;
    request(buf,n+8192);
    assert(strstr(response,"200 OK") && blocks==2050 && resets==before+1);
    n=snprintf(buf,sizeof buf,"POST /pcm HTTP/1.1\r\nX-MDMA: %s\r\nContent-Length: 8193\r\n\r\n",hub_code());
    request(buf,n);
    assert(!browser && strstr(response,"403") && blocks==2050);
    now+=6100;
    hub_poll(LOCAL);
    assert(!hub_connected() && hub_active());
    now+=120001;
    hub_poll(LOCAL);
    assert(!hub_active() && !*hub_code() && !*hub_title());
    assert(!hub_open(LOCAL));
    /* Reject inconsistent lengths, then close a full receive queue. */
    uint8_t frame[600]={0x45,0,0,40,[9]=6,[32]=0x50};
    assert(hub_input(frame,39)<0);
    frame[3]=39;assert(hub_input(frame,sizeof frame)<0);
    frame[3]=40;
    for(unsigned i=0;i<6;i++)assert(!hub_input(frame,sizeof frame));
    assert(hub_input(frame,sizeof frame)<0);
    hub_poll(0);
    assert(!hub_active());
    puts("Radio HTTP page, pairing, station command, 2048 stereo blocks, limits and teardown passed");
}
