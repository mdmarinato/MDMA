#include <assert.h>
#define DINGHY_HOST 1
#if MDMA_BLE_INTEROP_LAB
#define MDMA_BLE_CLOCK_HOST_TEST 1
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#endif
#define APP_VER "test"
#define main original_dinghy_main
#include "dinghy.c"
#undef main
static void usb_loss_ownership(void)
{
    key_press(77,1,48,100);
    key_press(midi_key_id(18,48),1,48,200);
    key_press(midi_key_id(34,48),1,48,300);
    key_press(midi_key_id(2,48),1,48,400);
    key_press(midi_key_id(16,127),3,127,500);
    play_from(60,100,16);
    qa_source=2;
    qa_midi(2,0xfa,0,0);
    const unsigned layers=groove_enabled;
    learn_armed=true;learn_target=3;
    monitor_message(1,0x91,48,100,fm1_ms);
    monitor_message(2,0x91,48,100,fm1_ms);
    midi_usb_session_lost();
    assert(key_used==3 && key_gate[1]==300 && !key_gate[3] && !voice.gate);
    assert(!monitors[0].active && monitors[1].active==1);
    assert(qa_running && groove_enabled==layers && learn_armed && !qa_save_pending);
    key_release(midi_key_id(34,48));
    assert(key_gate[1]==200);
    key_release(midi_key_id(18,48));
    assert(key_gate[1]==100);
    key_release(77);
    assert(!key_used && !key_gate[1]);

    play_from(61,100,17);
    qa_source=1;
    qa_midi(1,0xfa,0,0);
    qa_midi(1,0xf8,0,0);
    const unsigned held_step=qa_ticks;
    assert(qa_running && groove_enabled);
    midi_usb_session_lost();
    assert(voice.gate && !qa_running && !groove_enabled && !qa_clock_seen);
    qa_midi(1,0xf8,0,0);
    assert(!qa_running && !groove_enabled && qa_ticks==held_step);
    qa_midi(1,0xfb,0,0);
    assert(qa_running && groove_enabled && qa_ticks==held_step);
}


/* Continue after a USB session boundary must retain the same substep phase
 * as deliberate Stop/Continue. F8 while stopped and rival ports can't
 * advance it. Start remains the explicit reset. */
static void usb_continue_phase(void)
{
    for(unsigned phase=0;phase<6;++phase){
        unsigned expected[12];
        for(unsigned lost=0;lost<2;++lost){
            qa_source=1;
            qa_midi(1,0xfa,0,0);
            for(unsigned i=0;i<6+phase;++i){
                fm1_ms+=20;
                qa_midi(1,0xf8,0,0);
            }
            unsigned held=qa_ticks;
            if(lost)midi_usb_session_lost();
            else qa_midi(1,0xfc,0,0);
            assert(!qa_running && !groove_enabled && qa_ticks==held);
            if(lost)midi_usb_session_lost(); /* repeated boundary */
            for(unsigned i=0;i<3;++i){
                fm1_ms+=20;
                qa_midi(1,0xf8,0,0);
                qa_midi(2,0xfa,0,0);
                qa_midi(3,0xfb,0,0);
            }
            assert(!qa_running && qa_ticks==held);
            qa_midi(1,0xfb,0,0);
            assert(qa_running && !qa_beat_count && qa_ticks==held);
            for(unsigned i=0;i<12;++i){
                fm1_ms+=20;
                qa_midi(2,0xf8,0,0);
                qa_midi(3,0xfc,0,0);
                qa_midi(1,0xf8,0,0);
                assert(qa_running);
                if(!lost)expected[i]=qa_ticks;
                else if(qa_ticks!=expected[i]){
                    fprintf(stderr,"USB Continue phase %u, resumed pulse %u: expected %u, got %u\n",
                            phase,i+1,expected[i],qa_ticks);
                    assert(qa_ticks==expected[i]);
                }
            }
            qa_midi(1,0xfa,0,0);
            assert(!qa_ticks && !qa_clock_count);
            qa_midi(1,0xf8,0,0);
            assert(qa_ticks==1);
            qa_midi(1,0xfc,0,0);
        }
    }
    puts("USB Continue: all six pulse phases match Stop/Continue; rival ports and repeated loss isolated");
}

#if MDMA_BLE_INTEROP_LAB
static void follower_estimate(void)
{
    const unsigned rates[]={120,60,240,40};
    for(unsigned src=1;src<=3;++src)for(unsigned k=0;k<4;++k){
        qa_source=src;
        fm1_ms=UINT32_MAX-120;
        const uint32_t start=fm1_ms;
        qa_midi(src,0xfa,0,0);
        assert(!qa_tempo());
        for(unsigned i=0;i<=24;++i){
            fm1_ms=start+(2500u*i+rates[k]/2)/rates[k];
            qa_midi(src,0xf8,0,0);
            if(i<24)assert(!qa_tempo());
        }
        assert(qa_tempo()==rates[k] && qa_ticks==5);
        fm1_ms+=71;
        assert(!qa_tempo());
        qa_midi(src,0xfc,0,0);qa_midi(src,0xfb,0,0);
        assert(!qa_tempo() && qa_ticks==5);
        for(unsigned i=0;i<=24;++i){fm1_ms+=20;qa_midi(src,0xf8,0,0);}
        assert(qa_tempo()==125);
        fm1_ms+=40;qa_midi(src,0xf8,0,0);
        assert(!qa_tempo() && qa_clock_count==51 && qa_ticks==9);
        for(unsigned i=1;i<=24;++i){
            fm1_ms+=20;qa_midi(src,0xf8,0,0);
            assert(qa_tempo()==(i==24?125:0));
        }
        qa_midi(src,0xf8,0,0); /* same-ms batch */
        assert(!qa_tempo() && qa_clock_count==76);
        qa_midi(src,0xfc,0,0);
    }
    puts("MIDI follower: clean 24 intervals, wrap, loss, batching and resume passed");
}

/* Exercise actual native app_audio + groove_audio bar hook, not simulated UI time. */
static void ble_leader_render(void)
{
    int32_t out[512]={0};
    BleClockEvent event;
    qa_source=0;ble_clock_leader=1;ble_clock_peer=1;
    groove_enabled=0;
    groove_command=(groove_command&~255u)|120;
    groove_edits[active_city].bpm=120;
    app_audio(out,256);
    assert(ble_clock_state.armed);
    groove_enabled=GROOVE_DRUMS;
    uint32_t origin=mdma_audio_frame;
    app_audio(out,256);
    assert(ble_clock_pop(&ble_clock_state,&event) && event.status==0xfa && event.frame==origin);
    assert(ble_clock_pop(&ble_clock_state,&event) && event.status==0xf8 && event.frame==origin);
    unsigned count=0;
    for(unsigned block=0;block<180;++block){
        memset(out,0,sizeof out);
        app_audio(out,256);
        while(ble_clock_pop(&ble_clock_state,&event)){
            assert(event.status==0xf8);
            const uint32_t expected=origin+(uint32_t)(((uint64_t)++count*BLE_CLOCK_PERIOD+2879)/2880);
            assert(event.frame==expected);
        }
    }
    assert(count==((uint64_t)(mdma_audio_frame-origin)*2880/BLE_CLOCK_PERIOD));
    groove_enabled=0;
    app_audio(out,256);
    assert(ble_clock_pop(&ble_clock_state,&event) && event.status==0xfc);
    assert(!ble_clock_pop(&ble_clock_state,&event));
    ble_clock_leader=0;ble_clock_peer=0;
    puts("Native groove render drives actual BLE leader downbeat and 24PPQN, stop at next audio block");
}

static void ble_clock_session(void)
{
    unsigned expected[12];
    for(unsigned phase=0;phase<6;++phase){
        for(unsigned loss=0;loss<2;++loss){
            qa_source=3;
            qa_midi(1,0xfa,0,0);
            qa_midi(2,0xfa,0,0);
            assert(!qa_running);
            qa_midi(3,0xfa,0,0);
            assert(qa_running && !qa_ticks && !qa_clock_count);
            for(unsigned i=0;i<6+phase;++i)qa_midi(3,0xf8,0,0);
            unsigned step=qa_ticks;
            if(loss)midi_ble_session_lost();
            else qa_midi(3,0xfc,0,0);
            assert(!qa_running && !groove_enabled);
            qa_midi(3,0xf8,0,0);
            qa_midi(1,0xfa,0,0);
            qa_midi(2,0xfb,0,0);
            assert(!qa_running && qa_ticks==step);
            qa_midi(3,0xfb,0,0);
            assert(qa_running && qa_ticks==step);
            for(unsigned i=0;i<12;++i){
                qa_midi(1,0xf8,0,0);
                qa_midi(2,0xfc,0,0);
                qa_midi(3,0xf8,0,0);
                assert(qa_running);
                if(!loss)expected[i]=qa_ticks;
                else assert(expected[i]==qa_ticks);
            }
            qa_midi(3,0xfc,0,0);
        }
    }
    key_press(77,1,48,100);
    key_press(midi_key_id(2,48),1,48,200);
    key_press(midi_key_id(18,48),1,48,300);
    key_press(midi_key_id(34,48),1,48,400);
    play_from(60,100,48);
    qa_source=2;
    qa_midi(2,0xfa,0,0);
    monitor_message(1,0x91,48,100,fm1_ms);
    monitor_message(2,0x91,48,100,fm1_ms);
    monitor_message(3,0x91,48,100,fm1_ms);
    midi_ble_session_lost();
    assert(key_used==3 && key_gate[1]==300 && !voice.gate);
    assert(monitors[0].active==1 && monitors[1].active==1 && !monitors[2].active);
    assert(qa_running && groove_enabled);
    key_release_midi_channels(1,32);
    key_release(77);
    qa_midi(2,0xfc,0,0);
    puts("BLE selected clock: Start/Stop/Continue, six phases, rival ports and disconnect ownership passed");
}
#endif

int main(void)
{
    panel_defaults();
    /* Check every standard assignment on every channel on both inputs.
     * No message may leak into an adjacent channel or city. */
    static const uint8_t cc[]={7,10,74,71,91,94,93,95};
    for(unsigned port=1;port<=2;++port){
        for(unsigned channel=0;channel<LAYER_COUNT;++channel){
            for(unsigned k=0;k<8;++k){
                uint8_t before[6][4];
                uint8_t (*row)[4]=k<4?panel_mix[0]:panel_fx[0];
                memcpy(before,row,sizeof before);
                before[channel][k%4]=(17*port+channel*8+k)%128;
                qa_midi(port,0xB0+channel,cc[k],before[channel][k%4]);
                assert(!memcmp(row,before,sizeof before));
                assert((k<4?mix_controls:fx_controls)[channel]==pack_controls(row[channel]));
                assert(panel_mix[1][channel][0]==102 && !panel_fx[1][channel][0]);
            }
        }
    }
    panel_defaults();
    memset(panel_fx,0,sizeof panel_fx);
    panel_publish();
    qa_midi(1,0xB0,10,5);qa_midi(1,0xB0,74,47);qa_midi(1,0xB0,71,90);
    assert(panel_mix[0][0][MIX_PAN]==5&&panel_mix[0][0][MIX_FLT]==47&&panel_mix[0][0][MIX_RES]==90);
    qa_midi(1,0xB2,7,0); assert(panel_mix[0][2][MIX_VOL]==0&&panel_mix[0][3][MIX_VOL]==102);
    qa_midi(2,0xB2,7,127); assert(panel_mix[0][2][MIX_VOL]==127);
    qa_midi(1,0xB4,91,77);assert(panel_fx[0][4][FX_REV]==77);
    learn_target=7;learn_armed=true;qa_midi(1,0xB5,25,65);
    assert(!learn_armed && panel_fx[0][5][FX_SAT]==65);
    qa_midi(1,0xB1,25,99);assert(panel_fx[0][1][FX_SAT]==99);
    play_from(60, 100, 17);
    stop_from(60, 1); assert(voice.gate);
    stop_from(60, 18); assert(voice.gate);
    stop_from(60, 17); assert(!voice.gate);
    qa_source=1;
    qa_midi(2,0xFA,0,0);assert(!qa_running);
    qa_midi(1,0xFA,0,0);assert(qa_running&&groove_enabled==63);
    for(unsigned i=0;i<25;i++){
        fm1_ms=i*20;
        qa_midi(2,0xF8,0,0);
        qa_midi(1,0xF8,0,0);
    }
    assert(qa_ticks==5&&qa_external_bpm==125);
    qa_midi(1,0xFC,0,0);assert(!qa_running&&!groove_enabled);
    assert(qa_beat_count);fm1_ms+=2000;qa_midi(1,0xFB,0,0);assert(!qa_beat_count);assert(qa_running&&groove_enabled==63&&qa_ticks==5);
    qa_source=2;
    qa_midi(2,0xFA,0,0);
    for(unsigned i=0;i<25;++i){
        fm1_ms+=25;
        qa_midi(1,0xF8,0,0);
        qa_midi(2,0xF8,0,0);
    }
    assert(qa_external_bpm==100 && qa_ticks==5);
    assert(clock_gap_max==25 && !clock_jitter_max && !clock_gaps);
    fm1_ms+=55;qa_midi(2,0xF8,0,0);
    assert(clock_gap_max==55 && clock_jitter_max==30 && clock_gaps==1);
    qa_midi(1,0xFC,0,0);assert(qa_running);
    qa_midi(2,0xFC,0,0);assert(!qa_running);
    qa_source=1;
    qa_save_pending=true;
    qa_midi(1,0xB0,10,100);assert(panel_mix[0][0][MIX_PAN]==5);
    qa_midi(1,0xFA,0,0);assert(qa_ticks==5);
    qa_save_pending=false;
    usb_loss_ownership();
    usb_continue_phase();
#if MDMA_BLE_INTEROP_LAB
    follower_estimate();
    ble_clock_session();
    ble_leader_render();
#endif
    puts("MIDI: isolated source, clock/6, BPM, START/STOP/CONTINUE, CC7 passed");
}
