/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* The instrument and Advanced edit the same city strips and Studio parameters.
 * Only the existing audio ISR owns filter, delay and dynamics history. */
/* Keep the six synth indices valid even while editing a session strip. */
static unsigned router_extra;
static unsigned router_layer(void){return router_extra?LAYER_COUNT+router_extra-1:selected_layer;}
static const char *router_name(void){return router_extra==1?"SAMPLE":router_extra==2?"VOCAL":layer_label[selected_layer];}
static const char *router_label(unsigned section,unsigned knob)
{
    static const char *const bands[]={"LOW","LOW MID","HIGH MID","HIGH"};
    static const char *const duck[]={"DUCK DEPTH","ATTACK","RELEASE","CURVE"};
    static const char *const meters[]={"LAYER","SYNTH L","SYNTH R","LIMITING"};
    if(knob>=4)return "";
    switch(section){
    case ADV_MIXER:return mix_label[knob];
    case ADV_EQ:return bands[knob];
    case ADV_FX:return fx_label[knob];
    case ADV_DYNAMICS:return duck[knob];
    case ADV_VISUAL:return meters[knob];
    default:return "";
    }
}

static int router_min(unsigned section,unsigned knob)
{
    if(section==ADV_EQ)return -EQ_FLAT;
    return section==ADV_MIXER && knob==MIX_PAN?-64:0;
}

static int router_max(unsigned section,unsigned knob)
{
    if(section==ADV_VISUAL && knob==3)return 1;
    return (section==ADV_EQ?15:127)+router_min(section,knob);
}

static volatile uint8_t *router_parameter(unsigned section,unsigned knob)
{
    if(knob>=4)return 0;
    if(router_extra){
        PostControls *p=&post_controls[router_extra-1];
        if(section==ADV_MIXER)return &p->mix[knob];
        if(section==ADV_EQ)return &p->eq[knob];
        if(section==ADV_FX)return &p->fx[knob];
    }
    switch(section){
    case ADV_MIXER:return &panel_mix[active_city][selected_layer][knob];
    case ADV_FX:return &panel_fx[active_city][selected_layer][knob];
    case ADV_EQ:return &panel_eq[active_city][selected_layer][knob];
    case ADV_DYNAMICS:return &studio[DUCK_DEPTH+knob];
    default:return 0;
    }
}

static int router_value(unsigned section,unsigned knob)
{
    if(section==ADV_FX && knob<4){
        uint32_t fx=scene_effects(router_layer());
        if(fx)return (fx>>(8*knob))&127;
    }
    if(section==ADV_VISUAL && knob<4){
        if(knob==3)return peak_hold!=0;
        unsigned peak=knob?router_peak[knob-1]:router_extra?post_peak[router_extra-1]:panel_pcm_peaks[selected_layer];
        return peak>=32767?127:(int)(peak>>8);
    }
    volatile uint8_t *parameter=router_parameter(section,knob);
    return parameter?*parameter+router_min(section,knob):0;
}

static void router_turn(unsigned section,unsigned knob,int delta)
{
    volatile uint8_t *parameter=router_parameter(section,knob);
    if(!parameter || !delta)return;
    if(section==ADV_FX){
        volatile uint32_t *word=&scene_fx[active_city][fx_scene()][router_layer()];
        uint32_t value=*word;
        if(value){
            unsigned shift=8*knob;
            int old=(value>>shift)&127;
            unsigned next=delta>127-old?127:delta < -old?0:old+delta;
            *word=(value&~(127u<<shift))|(next<<shift);
            return;
        }
    }
    int old=*parameter;
    int limit=router_max(section,knob)-router_min(section,knob);
    *parameter=delta>limit-old?limit:delta < -old?0:old+delta;
    if(section==ADV_DYNAMICS || router_extra)return;
    if(section==ADV_MIXER && knob==MIX_VOL){
        if(!*parameter)panel_set_layers(qa_ready_mask & ~(1u<<selected_layer));
        else if(*parameter>old && !all_layers_break)panel_set_layers(qa_ready_mask | (1u<<selected_layer));
    }
    panel_publish_layer(selected_layer);
}
