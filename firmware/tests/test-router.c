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
    puts("Native mixer, EQ, FX, ducking and stereo meters passed");
    return 0;
}
