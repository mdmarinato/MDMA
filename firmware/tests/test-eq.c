#include <math.h>
#define main test_original_panel
#include "test-panel.c"
#undef main

static void finish_write(void)
{
    for(unsigned i=0;i<160 && mdma_store_pending(&groove_store);++i)save_probe_poll(false);
    assert(!mdma_store_pending(&groove_store));
}

static void confirm_save_action(unsigned row)
{
    page=PAGE_HOME;press(BTN_SAVE);assert(page==PAGE_SAVE);
    enc[ENC_SELECT]=row;panel_scan_knobs();
    if(row==SAVE_POINT){
        enc[ENC_ALGORITHM]=2;panel_scan_knobs();assert(save_action==2);
    }
    press(BTN_OCT_UP);
    assert(save_confirm);
    if(panel_buttons(1u<<BTN_OCT_UP,0))save_probe_poll(true);
    finish_write();
}

static void confirm_reset(bool all)
{
    press(BTN_GLO);release(BTN_GLO);
    enc[ENC_SELECT]=GLO_RESET-(int)global_row;panel_scan_knobs();
    if(reset_all_cities!=all){enc[ENC_ALGORITHM]=1;panel_scan_knobs();}
    press(BTN_OCT_UP);assert(global_confirmation==GLO_RESET+1);
    press(BTN_OCT_UP);assert(page==PAGE_HOME && !global_confirmation);
}

int main(void)
{
    memset(flash,255,sizeof flash);
    panel_defaults();save_probe_boot();
    page=PAGE_HOME;
    for(unsigned i=0;i<3;++i){
        fm1_ms+=FX_DOUBLE_MS+1; /* Independent passes, not a double click. */
        unsigned view=page;
        press(BTN_FX);release(BTN_FX);assert(page==view && knob_bank==BANK_FX);
        enc[ENC_KNOB1]=1;panel_scan_knobs();
        press(BTN_FX);release(BTN_FX);assert(page==view && knob_bank==BANK_EQ);
        enc[ENC_KNOB2]=1;panel_scan_knobs();
        press(BTN_HOME);assert(page!=view && knob_bank==BANK_EQ);
        press(BTN_FX);release(BTN_FX);assert(knob_bank==BANK_MIX);
    }
    const unsigned views[]={PAGE_HOME,PAGE_STAGE,PAGE_MIX};
    for(unsigned i=0;i<3;++i){
        page=views[i];groove_enabled=GROOVE_DRUMS;fill_active=fill_queued=false;
        press(BTN_SEQ);fm1_ms+=349;panel_buttons(0,0);assert(!fill_queued);
        ++fm1_ms;panel_buttons(0,0);assert(fill_queued);
        fm1_ms+=500;release(BTN_SEQ);assert(fill_queued && page==views[i]);
        press(BTN_SEQ);fm1_ms+=350;release(BTN_SEQ);assert(!fill_queued && page==views[i]);
        press(BTN_SEQ);fm1_ms+=100;release(BTN_SEQ);assert(page==PAGE_SEQ);
    }
    page=PAGE_HOME;groove_enabled=0;
    uint8_t raw[GROOVE_RECORD];
    panel_create_city();
    unsigned city=active_city,recipe=city_recipe[city];
    for(unsigned l=0;l<6;++l)
        for(unsigned k=0;k<4;++k)panel_eq[city][l][k]=(4*l+k)%16;
    panel_eq[0][0][0]=2;
    groove_encode(raw);
    memset(panel_eq,0,sizeof panel_eq);
    assert(groove_decode(raw,sizeof raw,true));
    for(unsigned l=0;l<6;++l)
        for(unsigned k=0;k<4;++k)assert(panel_eq[city][l][k]==(4*l+k)%16);
    assert(panel_eq[0][0][0]==2 && panel_eq[1][0][0]==EQ_FLAT);

    for(unsigned k=1;k<=4;++k){
        save_kind=k;save_action=0;
        save_probe_poll(true);finish_write();assert(point_present[k]);
    }
    save_probe_boot();assert(point_restore(2));
    page=PAGE_HOME;confirm_reset(false);
    assert(city_count==city+1 && city_recipe[city]==recipe && panel_eq[city][0][0]==EQ_FLAT);
    assert(panel_eq[0][0][0]==2 && point_present[1]);
    assert(point_restore(2) && panel_eq[city][0][0]==0);

    /* The previous save must not mask a corrupt reset after reboot. */
    assert(shape_set(step_key(city,0,0,0),0,1));
    assert(melody_write(city,1,0,1,48));
    confirm_save_action(SAVE_MAIN);
    assert(!strcmp(panel_notice,"SAVED AND VERIFIED"));
    groove_encode(raw);
    unsigned before_erases=erases;
    raw[5]=FACTORY_COUNT;
    raw[4]=0;
    assert(!request_city_write(0,raw,sizeof raw));
    assert(!request_city_write(1,raw,sizeof raw));
    assert(!request_city_write(0,(const uint8_t[]){0},1));
    assert(erases==before_erases);
    assert(!mdma_store_pending(&groove_store));

    live_expand=true;
    step_shapes[SHAPE_CAP]=(StepShape){step_key(city,0,0,2),{1}};
    draft.ready=draft.preview=true;
    page=PAGE_HOME;
    confirm_reset(true);
    assert(!extra_steps() && !draft.ready && !draft.preview);
    assert(city_count==FACTORY_COUNT && panel_eq[0][0][0]==EQ_FLAT);
    groove_encode(raw);
    assert(groove_decode(raw,sizeof raw,false));
    confirm_save_action(SAVE_MAIN);
    assert(!strcmp(panel_notice,"SAVED AND VERIFIED"));
    save_probe_boot();
    assert(groove_save_ready);
    assert(city_count==FACTORY_COUNT && panel_eq[0][0][0]==EQ_FLAT);
    confirm_save_action(SAVE_POINT);
    assert(!save_action && backup_bank==UNKNOWN_BANK);
    save_probe_boot();
    assert(point_present[1] && !point_present[2] && point_present[3] && point_present[4]);

    /* Evaluate every four-band setting against the unfactored expression.
     * Alternate signs and stereo channels to exercise negative coefficients. */
    for(unsigned code=0;code<65536;++code){
        uint32_t controls=0;
        for(unsigned k=0;k<4;++k)controls|=((code>>(4*k))&15u)<<(8*k);
        EqWeights w=eq_weights(controls);
        int sample=(int)((code*40503u)&65535u)-32768;
        unsigned ch=(code>>1)&1;
        int y=layer_eq(5,ch,sample,&w);
        const int32_t *v=eq_state[5][ch];
        int64_t expected=(int64_t)v[0]*eq_gain[code&15]
           +(int64_t)(v[1]-v[0])*eq_gain[code>>4&15]
           +(int64_t)(v[2]-v[1])*eq_gain[code>>8&15]
           +(int64_t)(sample-v[2])*eq_gain[code>>12];
        assert(y==(expected>>12));
    }
    puts("All 65536 EQ settings matched the original four-band sum");

    /* Check the gain in each EQ band at the layer mixer’s sample rate. */
    const double hz[]={35,360,1200,4500};
    for(unsigned band=0;band<4;++band){
        uint32_t controls=0x09090909u+(6u<<(8*band));
        EqWeights weights=eq_weights(controls);
        double input_energy=0,output_energy=0;
        memset(eq_state,0,sizeof eq_state);
        for(unsigned t=0;t<11025;++t){
            int sample=(int)(8000*sin(2*3.141592653589793*hz[band]*t/11025));
            int y=layer_eq(0,0,sample,&weights);
            if(t>500){input_energy+=(double)sample*sample;output_energy+=(double)y*y;}
        }
        assert(output_energy>1.2*input_energy);
    }
    puts("EQ PCM, banks, persistence, deletion and city and global resets passed");
}
