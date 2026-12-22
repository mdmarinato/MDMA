/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t plat_ms(void){return 22;}
static uint32_t plat_lock(void){return 0;}
static void plat_unlock(uint32_t mask){assert(mask==0);}
static void plat_net_udp_close(uint16_t port){assert(port==49152);}
static int plat_net_udp_open(uint16_t port,void (*cb)(void *,uint32_t,uint16_t,const uint8_t *,uint32_t,int64_t),void *ctx)
{
    assert(port==49152 && cb && !ctx);
    return 0;
}
#define MDMA_CLIP_INSERT
static unsigned inserted;
static int mdma_clip_post_begin(int playing){return playing;}
static void mdma_clip_post_frame(int *l,int *r){(void)l;(void)r;++inserted;}
#include "mdma_network_listen.h"

static uint8_t block[8192];
static int32_t mix[514];
static void render(void)
{
    memset(mix,0,sizeof mix);
    mix[512]=111;mix[513]=222;
    mdma_network_mix(mix,256,4096);
    assert(mix[512]==111 && mix[513]==222);
    for(unsigned i=0;i<512;i++)assert(mix[i]>=-32768 && mix[i]<=32767);
}
static void constant(int16_t l,int16_t r)
{
    for(unsigned i=0;i<sizeof block;i+=4){
        block[i]=(uint8_t)l;block[i+1]=(uint16_t)l>>8;
        block[i+2]=(uint8_t)r;block[i+3]=(uint16_t)r>>8;
    }
}
static void test_sample(void)
{
    creative_set(CREATIVE_TONE,127);
    for(unsigned i=0;i<CLIP_LEN;i++)clip_pcm[i]=(int16_t)(i*16-32768);
    int16_t original[CLIP_LEN];
    memcpy(original,clip_pcm,sizeof original);
    int32_t baseline[512];
    assert(creative_action(CREATIVE_GRAIN));render();
    memcpy(baseline,mix,sizeof baseline);
    creative_set(CREATIVE_BEND,0);creative_set(CREATIVE_SCAN,0);creative_set(CREATIVE_PAN,0);
    assert(creative_action(CREATIVE_LORENZ));render();
    assert(!memcmp(baseline,mix,sizeof baseline));
    creative_set(CREATIVE_BEND,127);creative_set(CREATIVE_SCAN,127);creative_set(CREATIVE_PAN,127);
    assert(creative_action(CREATIVE_LORENZ));render();
    assert(memcmp(baseline,mix,sizeof baseline));
    assert(mix[510]!=mix[511]);
    memcpy(baseline,mix,sizeof baseline);
    assert(creative_action(CREATIVE_LORENZ));render();
    assert(!memcmp(baseline,mix,sizeof baseline));
    Lorenz v={512,512,20*512};
    int wings=0;
    for(unsigned i=0;i<100000;i++){
        lorenz_advance(&v,80);
        assert(v.x>=-32768 && v.x<=32768 && v.y>=-32768 && v.y<=32768 && v.z>=-32768 && v.z<=32768);
        if(v.x>4096)wings|=1;
        if(v.x< -4096)wings|=2;
    }
    assert(wings==3);
    for(unsigned i=0;i<2048;i++){
        creative_set(CREATIVE_START,(i*13)&127);
        creative_set(CREATIVE_LENGTH,(i*53)&127);
        creative_set(CREATIVE_REVERSE,i&1);
        creative_set(CREATIVE_PITCH,i%25);
        creative_set(CREATIVE_SPEED,i&127);
        creative_set(CREATIVE_SIZE,i%128);
        render();
        assert(clip.length>=128 && clip.base+clip.length<=CLIP_LEN);
        assert(clip_read(0)==original[clip.base+(clip.reverse?clip.length-1:0)]);
    }
    assert(!memcmp(original,clip_pcm,sizeof original));
    assert(creative_action(CREATIVE_LOOP));
    creative_set(CREATIVE_START,0);creative_set(CREATIVE_LENGTH,127);
    creative_set(CREATIVE_REVERSE,0);creative_set(CREATIVE_PITCH,12);
    session_mod[0][0]=127;
    assert(creative_action(CREATIVE_LOOP));
    for(unsigned i=0;i<16;i++)render();
    assert(clip_env.attack && clip_env.env<5000);
    session_mod[0][0]=0;
    for(unsigned i=0;i<172;i++)render();
    mdma_network_mix(mix,68,4096);
    session_mod[0][5]=1;
    mdma_network_mix(mix,1,4096);
    assert(!clip_env.attack && clip_env.gain>=32512*32);
    session_mod[0][5]=0;
    sample_pattern.mode=SAMPLE_USER;sample_pattern.hits=1;
    sample_pattern.slice[0]=15;sample_pattern.pitch[0]=24;
    creative_transport(1);creative_step(63,0,2,1,0,0);render();
    for(unsigned i=0;i<126;i++)assert(!mix[i]);
    assert(mix[510]>0 && clip.rate==2048 && clip.base>3400);
    creative_transport(1);creative_step(0,1,2,1,0xffff,0xffff);render();
    assert(!mix[511] && !clip.gate);
    session_mod[0][1]=1;
    creative_transport(1);creative_step(0,0,2,1,0,0);render();
    assert(mix[510]>0); /* neutral gate, decay primed */
    session_mod[0][2]=0;
    render();
    assert(!mix[510] && !clip_env.env);
    session_mod[0][2]=127;
    session_mod[0][3]=2;
    render();
    assert(mix[510]>0);
    creative_transport(1);creative_step(0,1,2,1,0,0);render();
    assert(clip.gate && mix[510]>0 && clip_env.release);
    creative_transport(1);creative_step(0,0,2,1,0,0);render();
    assert(clip.gate && mix[510]>0 && !clip_env.release);
    creative_transport(1);creative_step(0,1,2,1,0,0);render();
    assert(clip_env.release && clip.gate);
    creative_set(CREATIVE_START,50);
    render();
    assert(!clip.gate && !mix[510]);
    creative_set(CREATIVE_START,0);
    session_mod[0][1]=session_mod[0][3]=0;
    sample_pattern.mode=SAMPLE_DERIVE;sample_pattern.variation=1;
    creative_transport(1);creative_step(0,1,0,1,0x1111,0);render();
    assert(clip.gate && sample_pattern.derived==0x2222 && sample_pattern.hits==1);
    creative_transport(0);render();
    assert(!clip.gate && !mix[511] && sample_pattern.playhead==16);
    sample_pattern.mode=SAMPLE_FREE;
}

static void test_radio_bar(void)
{
    hub_audio(0,0);
    constant(10000,20000);
    mdma_radio_level=100;
    hub_audio(block,sizeof block);hub_audio(block,sizeof block);
    creative_set(CREATIVE_MIX,127);creative_set(CREATIVE_TONE,127);
    render();
    assert(creative_capture_bar(240,1));
    render();assert(creative_bar_waiting() && !capture_progress);
    creative_step(31,0,0,0,0,0);render();assert(!creative_bar_waiting() && capture_progress==225);
    inserted=0;
    for(unsigned i=0;i<175 && !creative_ready();i++){
        if((i&7u)==0)hub_audio(block,sizeof block);
        render();
    }
    assert(creative_ready() && bar.frames==44100);
    /* The insert must start at the exact commit, even mid-block. */
    assert(inserted==256-(44100-225)%256);
    hub_audio(0,0);
    const unsigned offset=bar.offset;
    render();assert(bar.offset==(offset+256)%44100);
    assert(mix[511]>14500 && mix[511]<15500);
    int audible=mix[511];
    mdma_radio_level=0;render();assert(mix[511]==audible);
    assert(creative_action(CREATIVE_LIVE) && creative_ready());
    render();assert(!mix[511]);
    assert(creative_action(CREATIVE_LOOP));render();assert(mix[511]==audible);
    assert(creative_action(CREATIVE_CLEAR) && !creative_ready());
}

static void test_loop_banks(void)
{
    /* v0.9.9 periods, including both sides of the 130 BPM rate change. */
    static const unsigned cases[][3]={{60,176400,9},{120,88200,5},{130,81415,4},{240,44100,4}};
    uint8_t expected[BAR_CAPACITY];
    listening=primed=1;
    for(unsigned k=0;k<sizeof cases/sizeof *cases;k++){
        unsigned frames=cases[k][1],period=cases[k][2],count=0;
        assert(creative_capture_bar(cases[k][0],0));
        for(unsigned i=0;i<frames;i+=period){
            unsigned n=frames-i<period?frames-i:period;
            int sum=0;
            for(unsigned j=i;j<i+n;j++){
                int l=(int)((j*997u)&65535u)-32768,r=(int)((j*227u)&65535u)-32768;
                sum+=l+r;
                clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
            }
            /* Compute the companding segment independently by threshold. */
            int x=sum/(2*(int)n);
            unsigned v=(x<0?-x:x)+132,e=0;
            if(v>32767)v=32767;
            while(v>=(256u<<e))++e;
            expected[count++]=(x<0?128:0)+16*e+((v/(8u<<e))%16);
        }
        assert(creative_ready() && bar.frames==frames && bar.count==count);
        assert(!memcmp(clip_bar_pcm,expected,count));
        int l=0,r=0;
        clip_process(CREATIVE_LOOP,&l,&r,128,128);
        const unsigned revision=creative_wave_revision();
        assert(creative_capture_bar(120,0));
        for(unsigned i=0;i<44100;i++)clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
        if(k&1)capture_source_lost();
        else assert(creative_action(CREATIVE_CANCEL));
        assert(creative_ready() && creative_state()==CREATIVE_LOOP);
        assert(creative_wave_revision()==revision && bar.frames==frames && bar.offset==1);
        assert(bar.count==count && !memcmp(clip_bar_pcm,expected,count));
    }
}

/* T09. Keep a complete cycle of the audible take, starting away from its
 * seam. Compare every returned sample, including the exact starvation frame. */
static void test_replacement_replay(void)
{
    enum { cycle=44100 };
    static int32_t expected[cycle*2];
    listen_set(0);
    mdma_radio_level=0;
    creative_set(CREATIVE_MIX,127);
    creative_set(CREATIVE_TONE,127);
    constant(-12000,-8000);
    hub_audio(block,sizeof block);hub_audio(block,sizeof block);
    render();
    assert(creative_capture_bar(240,0));
    for(unsigned i=0;i<cycle;i++){
        int l=4000+i%12000,r=8000+i%8000;
        clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
    }
    assert(creative_ready() && bar.frames==cycle);
    const unsigned revision=creative_wave_revision();
    Take *original=active_take;
    enum { cancel_waiting, disconnect_recording, starve_recording };
    for(unsigned trial=cancel_waiting;trial<=starve_recording;trial++){
        hub_audio(0,0);
        hub_audio(block,sizeof block);hub_audio(block,sizeof block);
        render();
        const unsigned offset=bar.offset;
        assert(primed && offset>BAR_FADE);
        for(unsigned i=0;i<cycle;i++){
            int l=0,r=0;
            clip_process(CREATIVE_LOOP,&l,&r,128,128);
            expected[2*i]=l;expected[2*i+1]=r;
        }
        assert(bar.offset==offset && expected[0]>0);
        assert(creative_capture_bar(120,1));
        creative_step(31,0,0,0,0,0);
        if(trial==cancel_waiting){
            assert(creative_action(CREATIVE_CANCEL));
            assert(!bar_start && !capture_progress);
        }else{
            render();
            assert(capture_progress==225);
            if(trial==disconnect_recording)hub_audio(0,0);
        }
        unsigned heard=0;
        for(unsigned calls=0;heard<cycle && calls<200;calls++){
            const unsigned before=capture_progress;
            const unsigned n=cycle-heard<256?cycle-heard:256;
            memset(mix,0,sizeof mix);
            mdma_network_mix(mix,n,4096);
            const unsigned recorded=capture_progress-before;
            assert(recorded<=n);
            for(unsigned i=0;i<2*recorded;i++)assert(!mix[i]);
            assert(!memcmp(mix+2*recorded,expected+2*heard,2*(n-recorded)*sizeof *mix));
            heard+=n-recorded;
        }
        assert(heard==cycle && creative_ready() && !creative_bar_waiting());
        assert(creative_source_lost()==(trial!=cancel_waiting));
        assert(original==active_take && revision==creative_wave_revision());
        assert(bar.offset==offset);
    }
}

static void test_bar_capture(void)
{
    creative_set(CREATIVE_MIX,127);creative_set(CREATIVE_TONE,127);
    for(unsigned tempo=60;tempo<=240;tempo++){
        listening=primed=1;
        assert(creative_capture_bar(tempo,1) && creative_bar_waiting());
        int l=17000,r=13000;
        clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
        assert(!creative_ready());
        creative_step(4,0,0,0,0,0);
        assert(bar_start==5);
        bar_armed=0;bar_start=0;
        unsigned expected=(44100u*240u+tempo/2)/tempo;

        for(unsigned i=0;i<expected;i++){
            l=17000;r=13000;clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
            assert(creative_ready()==(i+1==expected));
        }
        assert(creative_state()==CREATIVE_LOOP && bar.count<=BAR_CAPACITY);
        assert(creative_bar() && !creative_midi_chop(60,100));
        assert(!creative_action(CREATIVE_GRAIN));
        int lo,hi;creative_wave(0,56,&lo,&hi);assert(lo==0 && hi>14600 && hi<15400);
        for(unsigned i=0;i<expected;i++){
            assert(bar.offset==i);
            l=r=0;clip_process(CREATIVE_LOOP,&l,&r,128,128);
            assert(l==r);
            if(i>BAR_FADE && i+BAR_FADE<expected)assert(l==hi);
        }
        assert(bar.offset==0 && bar.index==0);
    }
    assert(creative_capture_bar(120,1));
    creative_transport(0);assert(!creative_bar_waiting() && creative_ready() && creative_bar());
    assert(creative_action(CREATIVE_CAPTURE));
    for(unsigned i=0;i<4u*CLIP_LEN;i++){
        int l=17000,r=13000;clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
    }
    assert(creative_ready() && !creative_bar());
    for(unsigned i=0;i<CLIP_LEN;i++)assert(clip_pcm[i]==15000);
    const unsigned take=creative_wave_revision();
    /* Abort one frame before completion, including the longest period. */
    for(unsigned loop=0;loop<=1;loop++){
        for(unsigned loss=0;loss<=1;loss++){
            sample_pattern.mode=SAMPLE_USER;
            sample_pattern.solo=1;
            assert(loop?creative_capture_bar(60,0):creative_action(CREATIVE_CAPTURE));
            for(unsigned j=1;j<(loop?176400u:4u*CLIP_LEN);j++){
                int l=-14000,r=-6000;
                clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
            }
            event.at=0;
            creative_step(3,1,0,0,0,0);
            assert(!event.at);
            if(loss)capture_source_lost();
            else assert(creative_action(CREATIVE_CANCEL));
            assert(creative_ready() && creative_state()==CREATIVE_LOOP && !creative_bar());
            assert(sample_pattern.mode==SAMPLE_USER && sample_pattern.solo);
            assert(creative_wave_revision()==take);
            for(unsigned j=0;j<CLIP_LEN;j++)assert(clip_pcm[j]==15000);
        }
    }
    sample_pattern.mode=SAMPLE_FREE;
    sample_pattern.solo=0;
    assert(creative_capture_bar(120,1));
    assert(creative_action(CREATIVE_CANCEL));
    assert(creative_ready() && !creative_bar() && creative_state()==CREATIVE_LOOP);
    assert(creative_capture_bar(120,1));
    listen_set(0);
    assert(creative_source_lost() && creative_ready() && !creative_bar());
    assert(creative_wave_revision()==take && clip_pcm[0]==15000 && clip_pcm[CLIP_LEN-1]==15000);
    creative_set(CREATIVE_PITCH,12);creative_set(CREATIVE_START,0);
    creative_set(CREATIVE_LENGTH,127);creative_set(CREATIVE_REVERSE,0);
    clip.bend=190;clip.pan=60;
    assert(creative_midi_chop(60,100));
    assert(!clip.bend && !clip.pan);
    clip_region(0);
    unsigned heard=0,i=0;
    for(;i<20000 && chop_active;i++){
        int l=0,r=0;clip_process(CREATIVE_LOOP,&l,&r,128,128);
        heard+=l!=0;
    }
    assert(i>=4u*CLIP_LEN-4 && i<=4u*CLIP_LEN+4 && heard>16000);
    assert(creative_state()==CREATIVE_LIVE && creative_ready());
    assert(creative_midi_chop(72,100));
    clip_region(0);
    i=0;
    for(;i<12000 && chop_active;i++){
        int l=0,r=0;clip_process(CREATIVE_LOOP,&l,&r,128,128);
    }
    assert(i>=2u*CLIP_LEN-2 && i<=2u*CLIP_LEN+2);
    puts("CHOP MIDI one-shot, unchanged short PCM and 181 exact 4/4 Loop lengths passed");
}

static void tap(unsigned source,int16_t l,int16_t r)
{
    /* Both producers can run in one block. Only the chosen one writes. */
    mdma_bt_input_frame(1,source==1?l:-11000,source==1?r:-13000);
    mdma_usb_input_frame(72,1,source==2?l:17000,source==2?r:19000);
}

static void test_external_takes(void)
{
    listen_set(0);
    assert(!creative_input());
    for(unsigned source=1;source<=2;source++){
        creative_input_set(source);
        assert(creative_input()==source);
        assert(creative_action(CREATIVE_CAPTURE));
        assert(mdma_bt_taking()==(source==1) && mdma_usb_taking()==(source==2));
        if(source==2){
            render();render(); /* muted monitor waits for its startup queue */
            assert(mdma_usb_taking() && capture_progress==0);
        }
        for(unsigned i=0;i<4*CLIP_LEN;i+=256){
            render();
            for(unsigned j=0;j<256;j++)tap(source,4000,8000);
        }
        assert(creative_ready() && !creative_bar());
        for(unsigned i=0;i<CLIP_LEN;i++)assert(clip_pcm[i]==6000);
        unsigned revision=creative_wave_revision();
        assert(creative_capture_bar(240,1));
        render();
        for(unsigned i=0;i<256;i++)tap(source,11000,12000);
        assert(creative_bar_waiting() && !capture_progress);
        /* Unrelated network traffic and its disconnect must not change B. */
        constant(-20000,-20000);
        hub_audio(block,sizeof block);hub_audio(block,sizeof block);
        creative_step(31,0,0,0,0,0);
        render();
        hub_audio(0,0);
        for(unsigned i=0;i<256;i++)tap(source,0,0);
        assert(!creative_bar_waiting() && capture_progress==225);
        if(source==1)mdma_bt_input_frame(0,0,0);
        else mdma_usb_input_frame(73,1,32000,32000);
        assert(creative_source_lost() && creative_ready());
        assert(creative_wave_revision()==revision && !creative_bar());
        for(unsigned i=0;i<CLIP_LEN;i++)assert(clip_pcm[i]==6000);

        assert(creative_capture_bar(240,1));
        for(unsigned i=0;i<5;i++)render(); /* selected transport never ran */
        assert(creative_source_lost() && !creative_bar_waiting() && creative_ready());
        assert(creative_capture_bar(240,0));
        render();tap(source,-9000,-9000);
        creative_input_set(0);
        assert(creative_ready() && creative_wave_revision()==revision);
        creative_input_set(source);
        assert(creative_capture_bar(240,0));
        for(unsigned i=0;i<44100;i+=256){
            render();
            for(unsigned j=0;j<256;j++)tap(source,3000,9000);
        }
        assert(creative_ready() && creative_bar() && bar.frames==44100);
        assert(creative_wave_revision()==revision+1);
        for(unsigned i=0;i<bar.count;i++)assert(clip_bar_pcm[i]==bar_encode(6000));
        mdma_bt_input_frame(0,0,0);
        mdma_usb_input_frame(73,0,0,0);
        render();
        assert(mix[510]==bar_decode(bar_encode(6000)) && mix[511]==mix[510]);
    }
    creative_input_set(0);
    assert(!creative_action(CREATIVE_CAPTURE));
}

static void test_treatment_and_loop_gate(void)
{
    creative_action(CREATIVE_CLEAR);
    creative_set(CREATIVE_TONE,127);
    creative_input_set(1);
    assert(creative_capture_setup(0,0,1));
    for(unsigned i=0;i<64;i++){
        render();
        for(unsigned j=0;j<256;j++)tap(1,7000,7000);
    }
    assert(creative_ready() && creative_state()==CREATIVE_GRAIN);
    const unsigned revision=creative_wave_revision();
    assert(creative_capture_setup(240,1,2));
    creative_transport(0);
    assert(creative_clock_stopped() && !creative_source_lost() &&
           creative_state()==CREATIVE_GRAIN && creative_get(CREATIVE_TONE)==127 &&
           creative_wave_revision()==revision);
    assert(creative_capture_setup(240,0,2));
    for(unsigned i=0;i<44100;i+=256){
        render();
        for(unsigned j=0;j<256;j++)tap(1,6000,6000);
    }
    assert(creative_ready() && creative_bar() && creative_get(CREATIVE_TONE)==74);
    creative_set(CREATIVE_TONE,127);
    sample_pattern.mode=SAMPLE_USER;sample_pattern.hits=1;
    const unsigned pos=bar.offset;
    creative_step(0,1,0,0,0,0);render();
    assert(mix[510]==0 && bar.offset==pos+256);
    creative_step(0,0,0,0,0,0);render();
    assert(mix[510]==bar_decode(bar_encode(6000)) && bar.offset==pos+512);
    mdma_session_muted=1;render();
    assert(mix[510]==0 && bar.offset==pos+768);
    mdma_session_muted=0;render();
    assert(mix[510]==bar_decode(bar_encode(6000)) && bar.offset==pos+1024);
    creative_action(CREATIVE_CLEAR);
    sample_pattern=(SamplePattern)SAMPLE_DEFAULTS;
}

static void test_common_playback_modes(void)
{
    creative_input_set(0);listening=primed=1;
    creative_set(CREATIVE_START,0);creative_set(CREATIVE_LENGTH,127);
    creative_set(CREATIVE_REVERSE,0);creative_set(CREATIVE_PITCH,12);
    for(unsigned bar_take=0;bar_take<2;bar_take++){
        creative_input_set(0);listening=primed=1;
        sample_playback=SAMPLE_PUNCH;
        assert(creative_capture_setup(bar_take?240:0,0,0));
        unsigned frames=bar_take?44100:4u*CLIP_LEN;
        for(unsigned i=0;i<frames;i++){
            int l=12000,r=12000;clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
        }
        assert(creative_ready() && creative_playing(creative_state()) && chop_active);
        const unsigned revision=creative_wave_revision();
        for(unsigned i=0;i<frames+512 && creative_playing(creative_state());i++){
            int l=0,r=0;clip_process(creative_state(),&l,&r,128,128);
        }
        assert(creative_ready() && creative_state()==CREATIVE_LIVE && !chop_active);
        assert(creative_wave_revision()==revision);
        assert(creative_punch());
        assert(creative_action(CREATIVE_LIVE));
        sample_playback=SAMPLE_LOOP;sample_pattern.mode=SAMPLE_FREE;
        assert(creative_action(CREATIVE_LOOP));
        for(unsigned i=0;i<frames+512;i++){
            int l=0,r=0;clip_process(creative_state(),&l,&r,128,128);
        }
        assert(creative_playing(creative_state()) && creative_wave_revision()==revision);
        /* ARP takes over a running loop and transposes either capture size. */
        for(unsigned note=48;note<=72;note+=12){
            assert(creative_arp(note,0));render();
            assert(creative_playing(creative_state()) && creative_wave_revision()==revision);
            if(bar_take){
                assert(bar.offset==(128u<<((note-48)/12)));
                unsigned duration=44100u*2u>>((note-48)/12);
                for(unsigned i=256;i<duration;i++){
                    int l=0,r=0;clip_process(creative_state(),&l,&r,128,128);
                }
                assert(!chop_active && creative_state()==CREATIVE_LIVE);
            }else assert(clip.rate==(512u<<((note-48)/12)));
        }
        assert(creative_action(CREATIVE_LOOP));
        assert(creative_arp(60,1));render();
        creative_arp_release();
        for(unsigned frame=0;frame<64;frame++){
            int l=0,r=0;assert(chop_active);
            clip_process(creative_state(),&l,&r,128,128);
        }
        assert(!chop_active && creative_state()==CREATIVE_LIVE);
        assert(creative_arp(60,0));creative_arp_release();render();
        assert(chop_active && creative_state()==CREATIVE_LOOP);
        /* Slot B audibly modulates the Sample without writing slot A or Vocal. */
        session_mod[0][9]=127;session_mod[0][10]=127;session_mod[0][11]=64;
        assert(creative_action(CREATIVE_LOOP));render();assert(!mix[510]);
        assert(!session_mod[0][5] && !session_mod[1][9]);
        session_mod[0][9]=0;
        /* Optional mono 44.1 kHz signed 16-bit little-endian recording. */
        const char *path=getenv("MDMA_SAMPLE_PCM");
        if(path){
            listening=primed=1;
            FILE *file=fopen(path,"rb");assert(file);
            assert(creative_capture_setup(bar_take?240:0,0,0));
            for(unsigned i=0;i<frames;i++){
                int lo=fgetc(file),hi=fgetc(file);assert(lo>=0 && hi>=0);
                int l=(int16_t)(lo|(hi<<8)),r=l;
                clip_process(CREATIVE_CAPTURE,&l,&r,128,128);
            }
            fclose(file);
        }
        assert(creative_ready() && creative_action(CREATIVE_LOOP));
        unsigned recorded=creative_wave_revision();
        for(unsigned slot=0;slot<4;slot++){
            session_mod[0][4+4*slot]=20+slot*13;
            session_mod[0][5+4*slot]=35+slot*8;
        }
        for(unsigned second=0;second<22;second++){
            uint64_t energy=0;
            unsigned phase[4];
            memcpy(phase,clip_env.phase,sizeof phase);
            for(unsigned b=0;b<173;b++){
                render();
                for(unsigned j=0;j<512;j++)energy+=(int64_t)mix[j]*mix[j];
            }
            assert(energy && creative_wave_revision()==recorded && creative_playing(creative_state()));
            for(unsigned slot=0;slot<4;slot++){
                assert(phase[slot]!=clip_env.phase[slot]);
                assert(!session_mod[1][5+4*slot]);
            }
        }
        const uint8_t defaults[]=SESSION_MOD_DEFAULTS;
        for(unsigned j=0;j<SESSION_MOD_BYTES;j++)session_mod[0][j]=defaults[j];
        sample_playback=SAMPLE_BEAT;sample_beat_mode=SAMPLE_USER;sample_pattern.mode=SAMPLE_USER;sample_pattern.hits=1;
        creative_step(0,0,0,0,0,0);render();assert(clip.gate);
        creative_step(0,1,0,0,0,0);render();assert(!clip.gate);
        assert(creative_action(CREATIVE_CLEAR));
    }
    sample_playback=SAMPLE_LOOP;sample_pattern=(SamplePattern)SAMPLE_DEFAULTS;
    puts("Sample PUNCH one-shot, LOOP and BEAT gate passed on short and bar takes");
}

int main(void)
{
    assert(!creative_ready() && creative_state()==CREATIVE_LIVE);
    assert(!creative_action(CREATIVE_CAPTURE));
    assert(!creative_action(CREATIVE_LOOP) && !creative_action(CREATIVE_GRAIN));
    assert(creative_get(0)==127 && creative_get(3)==127);
    constant(10000,20000);
    hub_audio(block,sizeof block);hub_audio(block,sizeof block);
    render();assert(mix[0]==10000 && mix[1]==20000 && mdma_radio_peak==20000);
    mdma_radio_level=50;
    render();assert(mix[0]>5000 && mix[510]==5000 && mix[511]==10000 && mdma_radio_peak==10000);
    mdma_radio_level=0;
    render();assert(mix[0]>0 && mix[510]==0 && mix[511]==0 && !mdma_radio_peak);
    const uint32_t before=read_at;
    assert(creative_action(CREATIVE_CAPTURE));
    for(unsigned i=0;i<64;i++){
        if((i&7u)==0)hub_audio(block,sizeof block);
        assert(!creative_ready());
        render();assert(mix[0]==0 && mix[1]==0);
    }
    assert(read_at!=before && creative_ready() && creative_state()==CREATIVE_LOOP);
    for(unsigned i=0;i<CLIP_LEN;i++)assert(clip_pcm[i]==15000);
    creative_set(CREATIVE_MIX,200);assert(creative_get(CREATIVE_MIX)==127);
    render();assert(mix[510]==15000 && mix[511]==15000);
    mdma_radio_level=50;
    render();assert(mix[510]==20000 && mix[511]==25000);
    creative_set(CREATIVE_MIX,0);render();
    assert(mix[510]==5000 && mix[511]==10000);
    creative_set(CREATIVE_MIX,127);
    hub_audio(0,0);assert(!mdma_radio_peak);
    /* Live input stopped. The RAM loop must play across more than one seam. */
    for(unsigned i=0;i<130;i++){render();assert(mix[0]==15000 && mix[511]==15000);}
    assert(creative_action(CREATIVE_GRAIN));
    render();assert(mix[511]==15000);
    for(unsigned i=0;i<CLIP_LEN;i++)clip_pcm[i]=(i<CLIP_LEN/2)?-32768:32767;
    creative_set(CREATIVE_POSITION,127);
    for(unsigned i=0;i<40;i++)render();
    assert(mix[0]==32767);
    creative_set(CREATIVE_POSITION,0);
    for(unsigned i=0;i<40;i++)render();
    assert(mix[0]==-32768);
    for(unsigned i=0;i<512;i++){
        creative_set(CREATIVE_SIZE,i%128);
        creative_set(CREATIVE_POSITION,i%2?127:0);
        creative_set(CREATIVE_TONE,i%128);
        render();
    }
    test_sample();
    assert(creative_action(CREATIVE_LIVE) && creative_ready());
    render();assert(!mix[0] && !mix[511]);
    assert(creative_action(CREATIVE_CLEAR) && !creative_ready());
    for(unsigned i=0;i<CLIP_LEN;i++)assert(!clip_pcm[i]);
    mdma_radio_level=0;
    listen_set(1);
    constant(20000,-20000);
    for(unsigned i=0;i<16;i++)receive_audio(NULL,1,1,block,512,0);
    creative_set(CREATIVE_TONE,0);render();
    assert(mix[0]==20000 && mix[1]==-20000);
    assert(creative_action(CREATIVE_CAPTURE));render();
    listen_set(0);
    assert(creative_state()==CREATIVE_LIVE && !creative_ready());
    puts("Radio sampler, loop, Lorenz grains, trim, slices, user/derived gates, UDP cancellation and clearing passed");
    test_radio_bar();
    test_bar_capture();
    test_loop_banks();
    test_replacement_replay();
    test_external_takes();
    test_treatment_and_loop_gate();
    test_common_playback_modes();
}
