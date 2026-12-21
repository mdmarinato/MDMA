// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define MDMA_RADIO 1
#define MDMA_NETWORK 1
#define MDMA_BLE 1
static int ble;
static int mdma_ble_enabled(void){return ble;}
#include "../src/mdma_bluetooth.h"
#define BTR_RING 8192u
#define BTR_TARGET 6144u
#define RING_PUBLISH() ((void)0)
static int16_t btr_pcm[BTR_RING][2];
static uint32_t btr_r,btr_w,btr_phase,btr_rate=44100,now;
static int32_t btr_servo;
static int btr_primed,own_bta_attached,wifi,pairing,connected,fail;
static struct {int closing;} brl;
static struct {unsigned nmem;struct {uint8_t addr[6],bonded;} mem[4];} bta;
int mdma_network_active(void){return wifi;}
static uint32_t plat_ms(void){return now;}
static void plat_bt_receiver_codecs(unsigned n){assert(n==1);}
static int plat_bt_receiver_on(int on){
    own_bta_attached=1;
    if(!on)pairing=connected=0;
    return on && fail?-1:0;
}
static void plat_bt_receiver_pair(int on){pairing=on;}
static int plat_bt_receiver_pairing(void){return pairing;}
static int plat_bt_receiver_connected(void){return connected;}
static void bti_poll(void){}
static void own_bta_poll(void){}
static unsigned supply,core,locked,attempts,stuck;
static uint32_t plat_lock(void){assert(!locked);locked=1;return 512;}
static void plat_unlock(uint32_t flags){assert(flags==512 && locked);locked=0;}
static void fm1_vdc14_raise(unsigned level){
    assert(locked && level==7);
    if(++attempts>stuck)supply=level;
}
static unsigned fm1_vdc14(void){return supply;}
static void fm1_sysvdd_raise(unsigned level){
    assert(locked && supply==7 && level==15);
    if(!fail)core=level;
}
static unsigned fm1_sysvdd(void){return core;}
#include "../src/mdma_radio_power.h"
static unsigned balance=2048;
unsigned mdma_deck_b(void){return balance;}
#ifdef MDMA_BT_INPUT_LABS
#include "input.h"
#include "input-bank.h"
static unsigned observe;
static int test_begin_block(int primed){return observe || mdma_bt_begin_block(primed);}
#define mdma_bt_begin_block test_begin_block
#else
int mdma_bt_begin_block(int primed){(void)primed;return 0;}
void mdma_bt_input_frame(unsigned valid,int16_t l,int16_t r)
{
    (void)valid;(void)l;(void)r;
    assert(0 && "unexpected tap without capture");
}
#endif
#include "../src/mdma_bluetooth_service.h"

#ifdef MDMA_BT_INPUT_LABS
#include "input.h"
#include "input-bank.h"

static int16_t frames[256][2];
static unsigned received,gaps;

void mdma_bt_input_frame(unsigned valid,int16_t l,int16_t r)
{
    bank_frame(valid,l,r);
    if(!observe)return;
    if(!valid){++gaps;return;}
    assert(!gaps && received<256);
    frames[received][0]=l;
    frames[received++][1]=r;
}

static void feed_bank(int sign)
{
    int32_t bus[512]={0};
    btr_w=btr_r+(sign?BTR_TARGET:0);
    for(unsigned i=0;i<300;i++){
        unsigned j=(btr_r+i)&(BTR_RING-1);
        btr_pcm[j][0]=12000*sign;
        btr_pcm[j][1]=8000*sign;
    }
    mdma_bt_mix(bus,256);
}

/* The real receiver resets its interpolator when the phone reconnects.
 * Supply a full new queue before the next DAC callback. */
static void restart_receiver(unsigned rate)
{
    btr_r=btr_w;
    btr_primed=btr_phase=btr_servo=0;
    btr_rate=rate;
}

static void test_bt_reconnect(unsigned rate)
{
    Take *original=active_take;
    unsigned revision=creative_wave_revision();
    assert(creative_capture_bar(240,0));
    feed_bank(1);
    assert(capture_progress==256);
    restart_receiver(rate);
    feed_bank(-1);
    assert(!capture_pending && active_take==original);
    assert(creative_wave_revision()==revision);
    feed_bank(-1);
    assert(!capture_pending);

    /* A musician who explicitly cancels and rearms before the next
     * callback is requesting the new session, not continuing the old one. */
    assert(creative_capture_bar(240,0));
    feed_bank(1);
    assert(capture_progress==256);
    assert(creative_action(CREATIVE_CANCEL));
    restart_receiver(rate);
    assert(creative_capture_bar(240,0));
    feed_bank(-1);
    assert(capture_pending && capture_progress==256);
    assert(creative_action(CREATIVE_CANCEL));
    assert(active_take==original && creative_wave_revision()==revision);
}

static void test_bt_input(unsigned rate)
{
    InputLoop loop={0};
    Input in[SOURCES]={
        [SYNTH]={{{1234,-4321}},1,true},
        [BT]={{{0,0}},2,true},
        [USB_IN]={{{-6000,5000}},3,true}
    };
    DeckControls ctl={.deck.b={BT,2,true}};
    int32_t out[512];
    int16_t tap[256][2];
    const uint32_t start=UINT32_MAX-63,step=rate==44100?65536:71332;
    btr_rate=rate;
    btr_r=start;
    btr_w=start+BTR_TARGET;
    btr_servo=btr_phase=btr_primed=0;
    for(unsigned i=0;i<BTR_TARGET;i++){
        unsigned index=(start+i)&(BTR_RING-1);
        btr_pcm[index][0]=i*5;
        btr_pcm[index][1]=-(int)i*3;
    }
    for(unsigned i=0;i<512;i++)out[i]=in[SYNTH].pcm.ch[i%2];
    received=gaps=0;
    observe=1;
    mdma_bt_mix(out,256);
    assert(received==256 && !gaps);
    memcpy(tap,frames,sizeof tap);
    assert(btr_r-start==(256*step>>16) && btr_phase==((256*step)&65535));
    assert(input_arm(&loop,BT,in,256));
    for(int i=0;i<256;i++){
        int q15=(i*(int)step)>>1;
        assert(tap[i][0]==(q15*5>>15) && tap[i][1]==(-q15*3>>15));
        for(int c=0;c<2;c++){
            assert(out[2*i+c]==in[SYNTH].pcm.ch[c]+(tap[i][c]>>1));
            in[BT].pcm.ch[c]=tap[i][c];
        }
        Mix m=deck_process(&ctl,in,(Stereo){{1000,2000}},(Mix){0},true,UNITY,UNITY);
        if(i>=FADE){
            assert(m.host.ch[0]==tap[i][0] && m.host.ch[1]==tap[i][1]);
            assert(m.phones.ch[0]==tap[i][0]-6000 && m.phones.ch[1]==tap[i][1]+5000);
        }
        assert(input_record(&loop,in)==(i==255));
    }
    // A real short render must never publish the stale suffix as take B.
    assert(input_arm(&loop,BT,in,256));
    btr_w=btr_r+13;
    received=0;
    mdma_bt_mix(out,256);
    assert(gaps==1);
    assert(received>0 && received<=13 && btr_r==btr_w && !btr_primed);
    for(unsigned i=0;i<256;i++){
        in[BT].valid=i<received;
        in[BT].pcm=(Stereo){{frames[i][0],frames[i][1]}};
        assert(!input_record(&loop,in));
        Mix m=deck_process(&ctl,in,(Stereo){0},(Mix){0},true,UNITY,UNITY);
        if(i>=received+FADE)assert(!m.host.ch[0] && !m.host.ch[1]);
    }
    assert(!loop.tap.armed && !loop.written && !ctl.deck.b.armed);
    mdma_bt_mix(out,256);
    assert(gaps==2);
    observe=0;
    for(unsigned i=0;i<512;i++){
        Stereo replay=input_replay(&loop);
        assert(replay.ch[0]==tap[i%256][0] && replay.ch[1]==tap[i%256][1]);
    }
}
#endif

int main(void){
    int32_t out[512]={0};
    assert(!strcmp(mdma_bt_status(),"OFF"));
    wifi=1;ble=1;
    assert(mdma_bt_enable(1)<0 && !own_bta_attached && !attempts);
    ble=0;
    stuck=3;
    assert(mdma_bt_enable(1)==-2 && !locked && attempts==3 && !core && !own_bta_attached);
    fail=1;
    assert(mdma_bt_enable(1)==-2 && !locked && attempts==6 && supply==7 && !own_bta_attached);
    fail=0;stuck=7;supply=0;
    assert(mdma_radio_power_ready() && attempts==8 && !locked && core==15);
    fail=1;
    assert(mdma_bt_enable(1)<0 && !mdma_bt_enabled());
    fail=0;
    assert(mdma_bt_enable(1)==0 && !strcmp(mdma_bt_status(),"READY"));
    now=UINT32_MAX-100;
    mdma_bt_pair(1);
    assert(!strcmp(mdma_bt_status(),"PAIRING"));
    now+=59999;
    mdma_bt_poll();
    assert(mdma_bt_pairing());
    ++now;
    mdma_bt_poll();
    assert(!mdma_bt_pairing() && !strcmp(mdma_bt_status(),"READY"));
    mdma_bt_pair(1);
    connected=1;
    mdma_bt_poll();
    char id[5];
    assert(!mdma_bt_device(0,id));
    bta.nmem=1;
    bta.mem[0].addr[0]=0x2f;
    bta.mem[0].addr[1]=0x1a;
    bta.mem[0].bonded=1;
    assert(mdma_bt_device(0,id) && !strcmp(id,"1A2F") && !mdma_bt_device(4,id));
    mdma_bt_pair(1);
    assert(!pairing && !strcmp(mdma_bt_status(),"CONNECTED"));
    btr_r=UINT32_MAX-63;
    btr_w=btr_r+BTR_TARGET-1;
    uint32_t start=btr_r;
    mdma_bt_mix(out,256);
    assert(!btr_primed && btr_r==start);
    for(unsigned i=0;i<BTR_RING;i++){
        btr_pcm[i][0]=-32768;
        btr_pcm[i][1]=32767;
    }
    ++btr_w;
    mdma_bt_mix(out,256);
    assert(btr_r==start+256 && out[0]==-256 && out[126]==-16384 && out[511]==16383);
    btr_rate=48000;
    start=btr_r;
    mdma_bt_mix(out,256);
    assert(btr_r-start==278 && out[0]==-16640 && out[511]==32766);
    for(unsigned rate=44100;rate<=48000;rate+=3900){
        btr_rate=rate;
        /* A refill between callbacks keeps the last frame and fractional phase. */
        btr_r=UINT32_MAX-1;
        btr_w=0;
        btr_servo=0;
        btr_phase=2;
        btr_pcm[BTR_RING-1][0]=16384;
        btr_pcm[BTR_RING-1][1]=-16384;
        mdma_bt_mix(out,1);
        assert(btr_primed && btr_r==UINT32_MAX);
        btr_pcm[0][0]=-16384;
        btr_pcm[0][1]=16384;
        btr_w=1;
        out[0]=out[1]=0;
        mdma_bt_mix(out,1);
        /* First step leaves Q16 phase 0 or 5796. Half gain gives 8192 - phase/4. */
        const int expected=rate==44100?8192:6743;
        assert(btr_primed && out[0]==expected && out[1]==-expected);

        btr_r=UINT32_MAX;
        btr_w=0;
        btr_pcm[BTR_RING-1][0]=-30000;
        out[0]=42;out[1]=-42;
        mdma_bt_mix(out,1);
        assert(!btr_primed && !btr_phase && out[0]==42 && out[1]==-42);
        for(unsigned i=0;i<BTR_TARGET;i++){
            btr_pcm[i][0]=12000;
            btr_pcm[i][1]=-6000;
        }
        btr_w=1;
        mdma_bt_mix(out,1);
        assert(!btr_primed && out[0]==42);
        btr_w=BTR_TARGET;
        mdma_bt_mix(out,1);
        assert(btr_primed && out[0]==6042 && out[1]==-3042);
    }
#ifdef MDMA_BT_INPUT_LABS
    test_bt_input(44100);
    test_bt_input(48000);
    creative_input_set(1);
    test_receiver_bank(feed_bank);
    test_bt_reconnect(44100);
    test_bt_reconnect(48000);
#endif
    for(unsigned i=0;i<BTR_RING;i++){
        btr_pcm[i][0]=8192;btr_pcm[i][1]=-8192;
    }
    btr_w=btr_r+BTR_TARGET;
    balance=0;
    memset(out,0,sizeof out);
    mdma_bt_mix(out,64);
    assert(out[0]==4032 && out[1]==-4032 && !out[126] && !out[127]);
    balance=2048;
    mdma_bt_mix(out+128,64);
    assert(out[128]==64 && out[254]==4096 && out[255]==-4096);
    connected=0;
    mdma_bt_mix(out,64);
    assert(btr_r==btr_w && !btr_primed && !bt_mix_gain);
    mdma_bt_enable(0);
    brl.closing=1;
    assert(!strcmp(mdma_bt_status(),"CLOSING"));
    assert(mdma_bt_busy() && mdma_bt_enable(1)<0);
    brl.closing=0;
    assert(!mdma_bt_busy() && mdma_network_active());
    wifi=0;
    assert(mdma_bt_enable(1)==0);
    wifi=1;
    mdma_bt_poll();
    assert(mdma_bt_enabled() && mdma_network_active());
    return 0;
}
