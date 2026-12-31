/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define MDMA_NETWORK_TEST 1
#define MDMA_NATIVE_RADIO_LAB 1
#define MDMA_NETWORK 1
#define MDMA_RADIO 1
enum { BTN_OCT_DOWN,BTN_OCT_UP,BTN_ENV,PAGE_ADVANCED,ADV_WIFI,ADV_RADIO };
static int page=PAGE_ADVANCED,advanced_detail=1,advanced_row=ADV_WIFI;
static int bt, ble, safe_boot, take_active, radio, starts, saved=1, connection, muted;
static uint32_t scans;
static unsigned radio_choice,web;
static int mdma_bt_enabled(void){return bt;}
static int mdma_bt_busy(void){return bt;}
static int mdma_bt_connected(void){return bt==2;}
static int mdma_bt_pairing(void){return bt==3;}
static int quiet(void){return !muted;}
static unsigned draws;
static void panel_show(void){++draws;}
#include "mdma_network.h"
uint32_t mdma_ble_overflows(void){return 0;}
int mdma_ble_connected(void){return ble;}
static int powered;
int mdma_radio_power_ready(void){return powered;}
#ifndef MDMA_NATIVE_HUB_FIXTURE
int hub_active(void){return web;}
unsigned hub_revision(void){return web;}
int hub_open(uint32_t ip){assert(ip==0xc0000201u);web=1;return 0;}
void hub_close(void){web=0;}
#endif
static uint32_t now=10;
static uint32_t plat_ms(void){return now;}
static uint32_t plat_lock(void){return 0;}
static void plat_unlock(uint32_t x){(void)x;}
static void plat_net_udp_close(uint16_t port){assert(port==49152);}
static int plat_net_udp_open(uint16_t port,void (*handler)(void *,uint32_t,uint16_t,const uint8_t *,uint32_t,int64_t),void *context)
{
    assert(port==49152 && handler && !context);
    return 0;
}
#include "mdma_network_listen.h"

int mdma_network_service(int idle){return idle?0:1;}
int mdma_network_audio(void){return listening;}
int mdma_network_listen(void){listen_set(!listening);return 0;}
void mdma_network_start(void){starts++;radio=NET_START;}
void mdma_network_disconnect(void){listen_set(0);if(radio==NET_CONNECTED)radio=NET_READY;}
static unsigned scan_fixture, scan_reads;
int mdma_network_found(int i,char *s)
{
    if(scan_fixture){
        ++scan_reads;
        assert(i>=0 && i<12);
        if(i==0 || i==3){memset(s,'X',32);s[32]='!';return 1;}
        if(i==1){strcpy(s,"ignored");return 0;} /* rejected by driver */
        if(i==2){strcpy(s,"kept");return 1;} /* saved duplicate */
        if(scan_fixture==2 && i==5)return -1; /* end of scan */
        snprintf(s,33,"ap-%d",i);
        return 1;
    }
    if(i>1)return -1;
    strcpy(s,"example");
    return 1;
}
int plat_wifi_state(void){return radio;}
int plat_wifi_scan(void){return radio==NET_READY?0:-1;}
int plat_wifi_saved(int i,char *s)
{
    if(!saved || i!=0)return 0;
    strcpy(s,"kept");
    return 1;
}
int plat_wifi_join(const char *s,const char *p)
{
    assert(!strcmp(s,"example") && !strcmp(p,"aaaaaaaa"));
    connection++;
    radio=NET_JOIN;
    return 0;
}
uint32_t plat_wifi_scans(void){return scans;}
uint32_t plat_wifi_addr(void){return radio==NET_CONNECTED?0xC0000201u:0;}
void plat_wifi_forget(int i){assert(i==0);saved=0;}
void plat_wifi_on(int on){assert(!on);radio=NET_OFF;}
static void accept(void){assert(network_buttons(1u<<BTN_OCT_UP));}
static bool back(void){return network_buttons(1u<<BTN_OCT_DOWN);}
/* Compare the physical ring against a linear stream. Vary packet alignment,
 * cross both counter and slot boundaries and verify every interpolated frame. */
static void test_stereo_stream(void)
{
    static Frame source[2048*32];
    uint8_t wire[8193];
    uint32_t pos=0, frac=0;
    read_at=write_at=UINT32_MAX-3200;
    for(unsigned k=0;k<32;k++){
        for(unsigned j=0;j<2048;j++){
            unsigned i=k*2048+j;
            source[i]=(Frame){(int16_t)(i*701u),(int16_t)(i*131u+123u)};
        }
        memcpy(wire+1,source+2048*k,8192);
        hub_audio(wire+1,8192);
        if(k<2)continue;
        for(unsigned q=0;q<8;q++){
            int32_t out[512]={0};
            int correction=((int)((k+1)*2048-pos)-4096)/4;
            if(correction>256)correction=256;
            if(correction< -256)correction= -256;
            mdma_network_mix(out,256,4096);
            for(unsigned j=0;j<256;j++){
                Frame a=source[pos],b=source[pos+1];
                int f=frac>>2;
                assert(out[2*j]==a.l+((b.l-a.l)*f>>14));
                assert(out[2*j+1]==a.r+((b.r-a.r)*f>>14));
                frac+=65510+correction;
                pos+=frac>>16;
                frac&=65535;
            }
        }
    }
    hub_audio(0,0);
}
static void test_native_radio_owner(void)
{
    static Frame source[FRAMES];
    uint8_t block[8192];
    int32_t out[2]={0};
    assert(!listening && !web);
    web=1;assert(!native_radio_begin());web=0;
    listen_set(1);assert(!native_radio_begin());listen_set(0);
    hub_audio(block,0);
    uint32_t epoch=native_radio_begin();
    assert(epoch && listening==3 && !primed && !native_radio_begin());
    assert(!native_radio_capture_ready(epoch)&&!native_radio_capture_ready(0));
    /* Wrap both absolute counters and physical ring slots. */
    read_at=write_at=UINT32_MAX-3000;native_read_base=read_at;native_write_base=write_at;
    for(unsigned i=0;i<FRAMES;i++)source[i]=(Frame){(int16_t)(i*13u),(int16_t)(i*19u)};
    for(unsigned i=0;i<FRAMES/2048;++i){
        memcpy(block,source+2048*i,sizeof block);
        assert(native_radio_write(epoch,block,sizeof block)==1);
    }
    assert(write_at-read_at==FRAMES&&!native_radio_capture_ready(epoch));
    assert(native_radio_write(epoch,block,sizeof block)==0);
    assert(native_radio_write(epoch+1,block,4)==-1);
    assert(native_radio_write(epoch,block,3)==-1);
    hub_audio(block,8192);hub_audio(0,0);
    receive_audio(NULL,1,1,block,512,0);
    assert(listening==3 && write_at-read_at==FRAMES);
    for(unsigned i=0;i<FRAMES;i++){
        out[0]=out[1]=0;
        mdma_network_mix(out,1,4096);
        assert(out[0]==source[i].l && out[1]==source[i].r);
        assert(native_radio_capture_ready(epoch)==(i+1<FRAMES));
        assert(!native_radio_capture_ready(epoch+1));
    }
    assert(primed && read_at==write_at&&!native_radio_capture_ready(epoch));
    out[0]=123;out[1]=-123;mdma_network_mix(out,1,4096);
    assert(!primed && out[0]==123 && out[1]==-123);
    /* Rebuffer from fresh data, and stop during capture. */
    memset(block,0x11,sizeof block);
    assert(native_radio_write(epoch,block,sizeof block)==1);
    out[0]=out[1]=0;mdma_network_mix(out,1,4096);
    assert(!primed&&!out[0]&&!out[1]);
    assert(native_radio_write(epoch,block,sizeof block)==1);
    mdma_network_mix(out,1,4096);
    assert(primed&&out[0]==0x1111&&out[1]==0x1111&&native_radio_capture_ready(epoch));
    assert(creative_action(CREATIVE_CAPTURE));assert(capture_pending);
    assert(native_radio_stop(epoch));assert(!listening&&!capture_pending&&read_at==write_at&&!native_radio_capture_ready(epoch));
    NativePcmReport report;
    assert(native_radio_report(epoch,&report)&&!report.active&&!report.finished&&report.primes==2&&report.underruns==1);
    assert(report.accepted==FRAMES+4096&&report.played==FRAMES+1&&report.discarded==4095);
    uint32_t next=native_radio_begin();assert(next&&next!=epoch);
    assert(native_radio_write(epoch,block,4)==-1 && !native_radio_stop(epoch));
    assert(native_radio_write(next,block,4)==1);
    assert(native_radio_stop(next));
    /* A sub-prime finite authenticated tail is audible only after exact
     * owner completion, and stale/non-final tails cannot bypass priming. */
    uint32_t tail=native_radio_begin();assert(tail&&tail!=next);
    assert(native_radio_write(tail,block,400)==1);
    out[0]=out[1]=0;mdma_network_mix(out,1,4096);assert(!primed&&!out[0]&&read_at+100==write_at);
    assert(!native_radio_finish(next)&&native_radio_finish(tail)&&native_radio_finish(tail));
    assert(!native_radio_capture_ready(tail));
    assert(native_radio_write(tail,block,4)==-1);
    for(unsigned i=0;i<100;i++){out[0]=out[1]=0;mdma_network_mix(out,1,4096);assert(out[0]==0x1111&&out[1]==0x1111&&!native_radio_capture_ready(tail));}
    assert(read_at==write_at&&native_radio_stop(tail));
    assert(native_radio_report(tail,&report)&&report.finished&&report.primes==1&&!report.underruns&&report.accepted==100&&report.played==100&&!report.discarded);
    assert(!native_radio_report(epoch,&report));
    assert(!listening && read_at==write_at && !primed);
}

/* End-to-end host proof: consume the lab's decoded/resampled fixture through
 * the actual shared network mixer, not a second simulated PCM reader. */
static void test_native_radio_fixture(const char *path)
{
    FILE *in=fopen(path,"rb"),*ref=fopen(path,"rb");
    assert(in && ref);
    Frame block[2048],expected[256];int32_t out[512];
    uint32_t epoch=native_radio_begin();assert(epoch);
    unsigned total=0;int eof=0;
    while(!eof || write_at!=read_at){
        while(!eof && write_at-read_at<=FRAMES-2048u){
            size_t n=fread(block,sizeof(Frame),2048,in);
            if(n)assert(native_radio_write(epoch,(const uint8_t *)block,(uint32_t)n*4u)==1);
            if(n<2048){assert(!ferror(in));eof=1;}
        }
        uint32_t fill=write_at-read_at;
        if(!fill)break;
        assert(primed || fill>=2*START_FRAMES);
        unsigned n=fill>256?256:fill;
        assert(fread(expected,sizeof(Frame),n,ref)==n);
        memset(out,0,sizeof out);mdma_network_mix(out,n,4096);
        for(unsigned i=0;i<n;++i){
            assert(out[2*i]==expected[i].l && out[2*i+1]==expected[i].r);
        }
        total+=n;
    }
    assert(total>=2*START_FRAMES && fgetc(ref)==EOF && !ferror(ref));
    assert(native_radio_stop(epoch));
    fclose(ref);fclose(in);
    printf("Native lab PCM through real mixer: %u exact stereo frames\n",total);
}

/* Standalone TCP pipeline fixture links this existing real mixer harness
 * as a separate translation unit. No new firmware allocation or symbols. */
#ifdef MDMA_NATIVE_TCP_FIXTURE
uint32_t test_pcm_begin(void){return native_radio_begin();}
unsigned test_pcm_fill(void){return write_at-read_at;}
unsigned test_pcm_capacity(void){return FRAMES;}
int test_pcm_write(void *ctx,uint32_t epoch,const uint8_t *data,uint32_t n)
{(void)ctx;return native_radio_write(epoch,data,n);}
int test_pcm_stop(uint32_t epoch){return native_radio_stop(epoch);}
int test_pcm_finish(uint32_t epoch){return native_radio_finish(epoch);}
int test_pcm_report(uint32_t epoch,NativePcmReport *out){return native_radio_report(epoch,out);}
void test_pcm_mix(int32_t *out,unsigned n){mdma_network_mix(out,n,4096);}
int test_pcm_capture(void){return creative_action(CREATIVE_CAPTURE);}
int test_pcm_capture_pending(void){return capture_pending;}
unsigned test_pcm_chop_frames(void){return CLIP_LEN;}
unsigned test_pcm_clip_revision(void){return creative_wave_revision();}
int test_pcm_chop_snapshot(int16_t *out,unsigned n)
{
    if(!out||n!=CLIP_LEN||!creative_ready()||bar.frames)return 0;
    memcpy(out,clip_pcm,n*sizeof *out);return 1;
}
int test_pcm_clip_live(void){return creative_action(CREATIVE_LIVE);}
int test_pcm_clip_clear(void){return creative_action(CREATIVE_CLEAR);}
int test_pcm_bar_begin(unsigned bpm,int wait){return creative_capture_bar(bpm,wait);}
int test_pcm_bar_waiting(void){return creative_bar_waiting();}
unsigned test_pcm_capture_progress(void){return capture_progress;}
void test_pcm_downbeat(unsigned offset){creative_step(offset,0,0,0,0,0);}
void test_pcm_clock_stop(void){creative_transport(0);}
int test_pcm_clock_stopped(void){return creative_clock_stopped();}
int test_pcm_bar_snapshot(uint8_t *out,unsigned count,unsigned frames,unsigned period)
{
    if(!out||!creative_ready()||bar.count!=count||bar.frames!=frames||bar.period!=period)return 0;
    memcpy(out,clip_bar_pcm,count);return 1;
}
#endif

static void scan_result_boundaries(void)
{
    scan_fixture=1;
    scan_reads=0;
    network_refresh();
    assert(scan_reads==12 && net.count==10);
    assert(!strcmp(net.items[0].ssid,"kept") && net.items[0].slot==0);
    assert(strlen(net.items[1].ssid)==32 && net.items[1].ssid[31]=='X' &&
           net.items[1].ssid[32]==0 && net.items[1].slot==-1);
    assert(!strcmp(net.items[2].ssid,"ap-4"));
    assert(!strcmp(net.items[9].ssid,"ap-11"));

    scan_fixture=2;
    net.active=1;
    scan_reads=0;
    net.scan=2;
    net.sweep=scans;
    radio=NET_FAILED;
    network_poll();
    assert(!net.scan && net.state==NET_FAILED && scan_reads==6 && net.count==3);
    assert(!strcmp(net.items[2].ssid,"ap-4"));

    scan_fixture=0;
    radio=NET_OFF;
    memset(&net,0,sizeof net);
}

int main(int argc,char **argv)
{
    assert(argc==1 || argc==2);
    scan_result_boundaries();
    network_enter();
    safe_boot=1;accept();assert(!starts);
    safe_boot=0;bt=2;accept();assert(!starts && !net.active && !strcmp(net.notice,"RADIO POWER CHECK FAILED"));
    powered=1;accept();assert(starts==1 && net.active && net.scan==1);
    network_poll();assert(net.state==NET_START);
    radio=NET_READY;network_poll();assert(net.scan==2);
    scans++;network_poll();assert(!net.scan && net.count==2);
    network_turn(4);accept();assert(net.screen==NET_PASS);
    for(int i=0;i<7;++i)accept();
    network_turn(-2);accept();assert(!connection && net.screen==NET_PASS);
    network_turn(2);accept();network_turn(-2);accept();
    assert(connection==1 && !net.input[0] && !net.len);
    radio=NET_CONNECTED;muted=1;network_poll();assert(net.ip && net.save);
    muted=0;network_poll();assert(net.save && net.ip && bt==2);
    bt=3;network_poll();assert(net.save && net.ip);
    bt=0;ble=1;network_poll();assert(net.save && net.ip);
    ble=0;bt=1;network_poll();assert(!net.save && net.ip);
    bt=2;
    network_turn(3);
    assert(network_radio_requested(1u<<BTN_OCT_UP));
    assert(!network_radio_requested(1u<<BTN_OCT_DOWN));
    assert(!network_web_start());network_poll();
    assert(net.screen==NET_LIST && web && !net.audio);
    draws=0;advanced_row=ADV_RADIO;
    network_poll();assert(!draws);
    web++;network_poll();assert(draws==1);
    network_poll();assert(draws==1);advanced_row=ADV_WIFI;
    network_turn(1);accept();assert(net.notice && !listening && web);
    hub_close();network_poll();
    assert(net.screen==NET_LIST && !web);
    accept();network_poll();assert(net.audio);
    network_turn(-1);
    assert(network_radio_requested(1u<<BTN_OCT_UP));
    assert(network_web_start() && !web && listening);
    network_close();assert(mdma_network_active() && listening);
    int32_t audio[2]={30000,-30000};
    mdma_network_mix(audio,1,2048);
    assert(audio[0]==30000 && audio[1]==-30000);
    uint8_t packet[512];
    for(int i=0;i<512;i+=4){
        packet[i]=255;packet[i+1]=127;packet[i+2]=0;packet[i+3]=128;
    }
    for(int i=0;i<16;i++)receive_audio(NULL,1,1,packet,sizeof packet,0);
    mdma_network_mix(audio,1,2048);
    assert(audio[0]==32767 && audio[1]==-32768);
    /* UDP can refill between callbacks. The final frame is still valid
     * until the mixer actually runs short of interpolation input. */
    for(unsigned i=0;i<START_FRAMES+32 && write_at-read_at>1;i++){
        int32_t pair[2]={0};
        mdma_network_mix(pair,1,4096);
        assert(pair[0]==32767 && pair[1]==-32768);
    }
    assert(primed && write_at-read_at==1);
    /* A new browser title resets HTTP, never an active UDP tail. */
    hub_audio(0,0);
    assert(listening==1 && source_ip==1 && primed && write_at-read_at==1);
    uint8_t silence[512]={0};
    receive_audio(NULL,1,1,silence,4,0);
    int f=phase>>2;
    int32_t edge[2]={0};
    mdma_network_mix(edge,1,4096);
    assert(edge[0]==32767+((-32767*f)>>14) && edge[1]==-32768+2*f);
    int32_t gap[8]={0};
    mdma_network_mix(gap,4,4096);
    assert(!primed && write_at==read_at);
    for(int i=0;i<16;i++)receive_audio(NULL,1,1,packet,sizeof packet,0);
    int32_t resumed[2]={0};
    mdma_network_mix(resumed,1,4096);
    assert(resumed[0]==32767 && resumed[1]==-32768);
    now+=251;
    listen_expire(now);
    assert(!primed && read_at==write_at && source_ip==1);
    receive_audio(NULL,2,1,packet,sizeof packet,0);
    assert(read_at==write_at);
    now+=1750;
    receive_audio(NULL,2,1,packet,sizeof packet,0);
    assert(source_ip==2 && write_at-read_at==128);
    listen_set(0);
    uint8_t block[8192]={0};
    hub_audio(block,sizeof block);
    assert(listening==2 && write_at-read_at==2048);
    receive_audio(NULL,1,1,packet,sizeof packet,0);
    assert(write_at-read_at==2048);
    mdma_network_mix(audio,1,2048);
    assert(!primed);
    hub_audio(block,sizeof block);
    mdma_network_mix(audio,1,2048);
    assert(primed && write_at-read_at==4096);
    hub_audio(0,0);assert(!listening && write_at==read_at);
    /* Verify the TITLE reset at the actual mixer, over nonzero local PCM.
     * The TCP test owns the TITLE/authentication-to-reset ordering. */
    memset(block,0x11,sizeof block);
    hub_audio(block,sizeof block);hub_audio(block,sizeof block);
    int32_t mix_before[512]={0};
    mdma_network_mix(mix_before,256,4096);
    assert(mix_before[0]==0x1111 && write_at!=read_at);
    hub_audio(0,0);
    int32_t bed[2]={123,-123};
    memset(block,0x22,sizeof block);
    hub_audio(block,sizeof block);
    mdma_network_mix(bed,1,4096);
    assert(!primed && bed[0]==123 && bed[1]==-123);
    hub_audio(block,sizeof block);
    mdma_network_mix(bed,1,4096);
    assert(primed && bed[0]==123+0x2222 && bed[1]==-123+0x2222);
    hub_audio(0,0);
    /* Starve a primed stream, then restart without an explicit stop.
     * Preserve a one-frame startup packet but discard the old interpolation tail. */
    memset(block,0x33,sizeof block);
    hub_audio(block,sizeof block);
    hub_audio(block,sizeof block);
    for(unsigned i=0;i<17;i++){
        int32_t out[512]={0};
        mdma_network_mix(out,256,4096);
        if(!i)assert(out[0]==0x3333 && out[1]==0x3333);
    }
    assert(!primed);
    hub_audio(packet,4);
    int32_t fresh[2]={0};
    mdma_network_mix(fresh,1,4096);
    assert(!primed && !fresh[0] && !fresh[1]);
    memset(block,0,sizeof block);
    hub_audio(block,sizeof block);
    hub_audio(block,sizeof block-4);
    mdma_network_mix(fresh,1,4096);
    assert(primed && fresh[0]==32767 && fresh[1]==-32768);
    hub_audio(0,0);
    /* Exercise wraparound, underflow, a stalled DAC and stop/start during
     * a long HTTP stream at the FM-1 256-frame quantum. */
    read_at=write_at=UINT32_MAX-1000;
    for(unsigned k=0;k<sizeof block;k+=sizeof packet)memcpy(block+k,packet,sizeof packet);
    /* Fill the configured ring across counter wrap. One extra HTTP block
     * must leave every unread sample intact. */
    for(unsigned k=0;k<FRAMES/2048+1;k++){
        for(unsigned i=0;i<sizeof block;i+=4)block[i]=k;
        hub_audio(block,sizeof block);
    }
    assert(write_at-read_at==FRAMES);
    for(unsigned i=0;i<FRAMES;i++){
        int32_t out[2]={0};
        mdma_network_mix(out,1,4096);
        if(i<FRAMES-64)assert(primed);
        if(i%2048==1024)assert(out[0]==32512+(int)(i/2048) && out[1]==-32768);
    }
    hub_audio(0,0);
    for(unsigned k=0;k<sizeof block;k+=sizeof packet)memcpy(block+k,packet,sizeof packet);
    unsigned played=0;
    for(unsigned t=0;t<2048;t++){
        hub_audio(block,sizeof block);
        assert(write_at-read_at<=FRAMES);
        if(t%89==0)hub_audio(0,0);
        unsigned chunks=t%37==0?0:t%41==0?24:8;
        for(unsigned j=0;j<chunks;j++){
            int32_t mix[514]={[512]=12,[513]=13};
            mdma_network_mix(mix,256,2048);
            if(mix[0]){assert(mix[0]==16383 && mix[1]==-16384);played++;}
            assert(mix[512]==12 && mix[513]==13 && write_at-read_at<=FRAMES);
        }
    }
    assert(played>14500);
    hub_audio(0,0);assert(!primed && !listening && write_at==read_at);
    test_stereo_stream();
    test_native_radio_owner();
    if(argc==2)test_native_radio_fixture(argv[1]);
    network_enter();network_turn(5);accept();assert(net.screen==NET_ACTION);
    network_turn(2);accept();assert(net.screen==NET_FORGET);
    assert(back() && saved && net.screen==NET_ACTION);
    network_turn(2);accept();accept();assert(!saved && !listening);
    network_poll();network_turn(2);accept();network_poll();
    assert(!mdma_network_active() && net.state==NET_OFF && !back());
    assert(bt==2);
    puts("Native Wi-Fi controls, audio mix, safe boot and shared receiver passed");
}
