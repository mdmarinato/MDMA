#include <assert.h>
#define DINGHY_HOST 1
#define APP_VER "test"
#define main original_dinghy_main
#include "dinghy.c"
#undef main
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
    puts("MIDI: isolated source, clock/6, BPM, START/STOP/CONTINUE, CC7 passed");
}
