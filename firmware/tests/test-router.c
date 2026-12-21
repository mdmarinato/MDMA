/* SPDX-License-Identifier: GPL-3.0-only */
#define main original_panel_tests
#include "test-panel.c"
#undef main

int main(void)
{
    panel_defaults();
    selected_layer=2;
    active_city=0;
    panel_set_layers(GROOVE_ALL);
    const unsigned sections[]={ADV_MIXER,ADV_EQ,ADV_FX,ADV_DYNAMICS};
    for(unsigned i=0;i<4;i++){
        unsigned section=sections[i];
        for(unsigned k=0;k<4;k++){
            assert(*router_label(section,k));
            router_turn(section,k,INT32_MIN);
            assert(router_value(section,k)==router_min(section,k));
            if(section==ADV_MIXER && k==MIX_VOL)assert(!(groove_enabled&(1u<<2)));
            router_turn(section,k,INT32_MAX);
            assert(router_value(section,k)==router_max(section,k));
        }
    }
    assert(groove_enabled==GROOVE_ALL);
    assert(mix_controls[2]==0x7f7f7f7fu && fx_controls[2]==0x7f7f7f7fu);
    assert(eq_controls[2]==0x0f0f0f0fu && studio[DUCK_CURVE]==127);
    assert(!panel_fx[1][2][1] && !panel_fx[0][1][1]);
    const int32_t stereo[]={-32768,0,1000,-8192,2,100};
    router_measure(stereo,3);
    assert(router_value(ADV_VISUAL,1)==127 && router_value(ADV_VISUAL,2)==32);
    router_turn(ADV_VISUAL,2,42);
    assert(router_value(ADV_VISUAL,2)==32);
    assert(router_peak[0]==32768 && router_peak[1]==8192);
    const int32_t silence[2]={0};
    router_measure(silence,1);
    assert(router_peak[0]==30720 && router_peak[1]==7680);
    /* Neutral blocks preserve full-rate stereo, including after clearing FX. */
    panel_meter_active=true;
    for(unsigned id=0;id<POST_COUNT;id++){
        router_extra=id+1;
        assert(post_begin(id));
        int l=12345,r=-6789;
        post_frame(id,&l,&r);
        assert(l==12345 && r==-6789 && post_peak[id]==12345);
        router_turn(ADV_MIXER,1,63);post_begin(id);
        post_frame(id,&l,&r);assert(!l && r==-6789);
        for(unsigned k=0;k<4;k++){
            router_turn(ADV_FX,k,95);
            router_turn(ADV_EQ,k,k&1?5:-5);
        }
        router_turn(ADV_MIXER,2,-12);
        assert(post_begin(id));
        int tail=0;
        for(int j=0;j<4800;j++){
            l=r=j<24?21000:0;
            post_frame(id,&l,&r);
            assert(!l && r>=-32768 && r<=32767);
            if(j>4050 && r)tail++;
        }
        assert(tail);
        post_controls[id]=(PostControls)POST_DEFAULTS;
        post_begin(id);l=456;r=-123;post_frame(id,&l,&r);
        assert(l==456 && r==-123);
        page=PAGE_ADVANCED;advanced_row=ADV_FX;advanced_detail=true;
        groove_enabled=1;live_scene=0;
        panel_advanced_buttons(1u<<BTN_REC);
        router_turn(ADV_FX,1,86);
        assert(router_value(ADV_FX,1)==86);
        live_scene=1;assert(!router_value(ADV_FX,1));
        live_scene=0;assert(router_value(ADV_FX,1)==86);
        panel_advanced_buttons(1u<<BTN_ENV);
        assert(!scene_effects(router_layer()));
        const PostControls saved=post_controls[id];
        post_controls[id]=(PostControls)POST_DEFAULTS;
        const PostControls dry=post_controls[id];
        gesture_active=true;
        live_gesture[0]=-20;live_gesture[1]=24;live_gesture[2]=80;live_gesture[3]=64;
        for(unsigned j=0;j<8;j++)assert(post_begin(id));
        assert((post_state[id].mix>>16&127)==54);
        assert(post_state[id].fx==(40u|12u<<8|32u<<24));
        l=456;r=-123;
        post_frame(id,&l,&r);
        assert(l!=456 || r!=-123);
        assert(!memcmp(&dry,&post_controls[id],sizeof dry));
        gesture_active=false;
        for(unsigned j=0;j<8;j++)post_begin(id);
        l=456;r=-123;post_frame(id,&l,&r);
        assert(l==456 && r==-123);
        assert(!memcmp(&dry,&post_controls[id],sizeof dry));
        post_controls[id]=saved;
    }
    puts("Session inserts, neutral PCM, meters, stereo pan, tails and automated FX passed");
    puts("Native mixer, EQ, FX, ducking and stereo meters passed");
    return 0;
}
