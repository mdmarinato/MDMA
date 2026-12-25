/* SPDX-License-Identifier: GPL-3.0-only */
#define MDMA_CREATIVE_UI_TEST 1
#define main panel_suite
#include "test-panel.c"
#undef main

static void finish_write(void)
{
    for(unsigned i=0;i<40 && mdma_store_pending(&groove_store);i++)save_probe_poll(false);
    assert(!mdma_store_pending(&groove_store));
}
static bool fail_read(void *ctx,uint32_t addr,void *dest,uint32_t len)
{
    (void)ctx;(void)addr;(void)dest;(void)len;
    return false;
}

static void session_save_round_trip(void)
{
    for(unsigned sample=0;sample<2;sample++){
        panel_defaults();
        memset(flash,255,sizeof flash);
        save_probe_boot();groove_autosave_boot();
        page=PAGE_HOME;active_city=0;
        panel_reset_city(0);panel_reset_city(1);
        groove_edits[0].lead=(uint8_t)lead_cutoff_position;
        const unsigned step=step_key(0,0,0,3),neighbor=step_key(1,0,0,5);
        assert(shape_set(neighbor,0,2));
        save_kind=RETURN_POINT_KIND;save_action=0;
        save_probe_poll(true);finish_write();
        save_kind=0;save_probe_poll(true);finish_write();

        uint8_t base[GROOVE_RECORD],live[GROOVE_RECORD],saved[GROOVE_RECORD],copy[GROOVE_RECORD];
        uint32_t n;
        assert(mdma_store_load(&groove_store,0,base,sizeof base,&n) && n==sizeof base);
        assert(mdma_store_load(&groove_store,RETURN_POINT_KIND,copy,sizeof copy,&n) && n==sizeof copy);
        const unsigned neighbor_bpm=groove_edits[1].bpm,bpm=groove_edits[0].bpm;
        sample_focus=sample;vocal_focus=!sample;
        if(sample){creative_mock_ready=true;creative_mock_state=CREATIVE_LOOP;}
        else{strcpy(vocal_text,"HELLO WORLD");vocal_compile(vocal_text);vocal_mode=VOCAL_LOOP;}
        assert(project_encode(live) && !memcmp(live,base,sizeof live));
        ++groove_edits[0].bpm;
        assert(shape_set(step,0,3));
        assert(project_encode(live) && memcmp(live,base,sizeof live));

        press(BTN_SAVE);release(BTN_SAVE);
        const unsigned erase_before=erases;
        press(BTN_OCT_UP);assert(save_confirm);
        assert(!panel_buttons(1u<<BTN_OCT_DOWN,0) && !save_confirm);
        assert(!mdma_store_pending(&groove_store) && erases==erase_before);
        assert(mdma_store_load(&groove_store,0,saved,sizeof saved,&n) && !memcmp(saved,base,sizeof saved));
        assert(project_encode(saved) && !memcmp(saved,live,sizeof saved));
        assert(sample?creative_ready():vocal_mode==VOCAL_LOOP && !strcmp(vocal_text,"HELLO WORLD"));

        press(BTN_OCT_UP);assert(save_confirm);
        assert(panel_buttons(1u<<BTN_OCT_UP,0) && !save_confirm);
        /* Mirror the session stop performed by the target caller. */
        if(sample)creative_action(CREATIVE_LIVE);
        else{vocal_beat_on=false;vocal_send(SAY_STOP,0);}
        save_probe_poll(true);finish_write();
        assert(mdma_store_load(&groove_store,0,saved,sizeof saved,&n) && !memcmp(saved,live,sizeof saved));
        assert(sample?creative_ready():!strcmp(vocal_text,"HELLO WORLD"));

        /* Model the cold-session state separately: boot only reloads flash. */
        creative_action(CREATIVE_CLEAR);vocal_mode=VOCAL_ONCE;
        strcpy(vocal_text,VOCAL_DEFAULT_TEXT);vocal_compile(vocal_text);
        clear_live_steps();groove_edits[0].bpm=bpm;
        save_probe_boot();
        assert(groove_edits[0].bpm==bpm+1 && shape_index(step)>=0);
        assert(!creative_ready() && !strcmp(vocal_text,VOCAL_DEFAULT_TEXT));
        assert(point_restore(RETURN_POINT_KIND));
        assert(groove_edits[0].bpm==bpm && shape_index(step)<0);
        assert(groove_edits[1].bpm==neighbor_bpm && shape_index(neighbor)>=0);
        assert(mdma_store_load(&groove_store,RETURN_POINT_KIND,saved,sizeof saved,&n) && !memcmp(saved,copy,sizeof saved));
        sample_focus=vocal_focus=false;
    }
}

/* City generation and the white-key route use the actual panel handlers.
 * The asynchronous store owns a snapshot; creating a new city must not
 * be silently detached from its selection or rewrite that snapshot. */
static void city_generation_during_autosave(void)
{
    assert(!mdma_store_pending(&groove_store));
    memset(flash,255,sizeof flash);
    panel_defaults();
    reset_all_cities=true;panel_factory_reset();
    save_probe_boot();groove_autosave_boot();
    record_monitor=true;take_active=false;glo_held=fx_picker=false;
    qa_source=qa_running=groove_enabled=groove_sounding=0;
    assert(city_count==FACTORY_COUNT && active_city==0 && groove_save_ready);
    for(unsigned expected=FACTORY_COUNT;expected<CITY_COUNT-1;++expected){
        page=PAGE_GLO;global_row=GLO_CREATE;global_confirmation=0;
        press(BTN_OCT_UP);release(BTN_OCT_UP);
        press(BTN_OCT_UP);release(BTN_OCT_UP);
        assert(page==PAGE_HOME && city_count==expected+1 && active_city==expected);
    }
    fm1_ms+=AUTOSAVE_SILENCE_MS;
    groove_autosave();
    assert(background_save && mdma_store_pending(&groove_store));
    save_probe_poll(false);
    assert(groove_store.phase==S_PROGRAM);
    uint8_t staged[GROOVE_RECORD], flash_before[sizeof flash];
    memcpy(staged,groove_store.stage,sizeof staged);
    memcpy(flash_before,flash,sizeof flash_before);
    const unsigned before=erases;
    page=PAGE_GLO;global_row=GLO_CREATE;global_confirmation=0;
    press(BTN_OCT_UP);release(BTN_OCT_UP);
    press(BTN_OCT_UP);release(BTN_OCT_UP);
    assert(page==PAGE_HOME && city_count==CITY_COUNT);
    assert(active_city==CITY_COUNT-1);
    assert(!memcmp(staged,groove_store.stage,sizeof staged) && erases==before);
    assert(!memcmp(flash_before,flash,sizeof flash_before));
    /* At the city limit no extra row may be created. */
    page=PAGE_GLO;global_row=GLO_CREATE;global_confirmation=0;
    press(BTN_OCT_UP);release(BTN_OCT_UP);
    press(BTN_OCT_UP);release(BTN_OCT_UP);
    assert(city_count==CITY_COUNT && active_city==CITY_COUNT-1);
    page=PAGE_HOME;
    for(unsigned l=0;l<LAYER_COUNT;++l){
        panel_select_layer(l);
        assert(!panel_key(0));
        unsigned first=key_in;
        panel_play_key(0,l,0,48);
        assert(key_pending);
        if(l==0 || l==2 || l==5){
            assert(key_in!=first && key_hits[first].layer==l);
            keys_audio();
        }else{
            assert(key_gate[l]);
            key_release(0);assert(!key_gate[l]);
        }
        direct_keys=0;
    }
    finish_write();
    uint8_t saved[GROOVE_RECORD];
    assert(mdma_store_load(&groove_store,0,saved,sizeof saved,0));
    assert(!memcmp(staged,saved,sizeof staged));
    assert(project_unpack(project_work,saved) && project_work[5]==CITY_COUNT-1);
    /* The existing manual ALL CITIES confirmation stores the full set. */
    press(BTN_SAVE);release(BTN_SAVE);
    assert(page==PAGE_SAVE && save_row==SAVE_MAIN && !save_current_city);
    press(BTN_OCT_UP);release(BTN_OCT_UP);assert(save_confirm);
    assert(panel_buttons(1u<<BTN_OCT_UP,0));
    save_probe_poll(true);
    assert(mdma_store_pending(&groove_store) && !background_save);
    memcpy(staged,groove_store.stage,sizeof staged);
    city_select(0,false);assert(active_city==CITY_COUNT-1);
    assert(!memcmp(staged,groove_store.stage,sizeof staged));
    finish_write();
    assert(!strcmp(panel_notice,"SAVED AND VERIFIED"));
    uint8_t recipes[CITY_COUNT];memcpy(recipes,city_recipe,sizeof recipes);
    city_count=FACTORY_COUNT;active_city=0;
    save_probe_boot();
    assert(city_count==CITY_COUNT && active_city==CITY_COUNT-1);
    assert(!memcmp(recipes,city_recipe,sizeof recipes));
    puts("City generation at capacity during autosave, white-key routing, snapshot isolation and explicit save/reload passed");
}

/* OP11 is a mix break, not a hardware/input fault. On the stage, an
 * explicit layer key is the user's request to play that layer alone. */
static void op11_stage_layer_escape(void)
{
    static const unsigned targets[]={CITY_COUNT,FACTORY_COUNT,CITY_COUNT};
    static const unsigned stage_pages[]={PAGE_HOME,PAGE_STAGE,PAGE_MIX};
    static const unsigned layer_keys[]={10,13,15,17,20,22};
    for(unsigned scenario=0;scenario<3;++scenario){
        assert(!mdma_store_pending(&groove_store));
        memset(flash,255,sizeof flash);
        panel_defaults();reset_all_cities=true;panel_factory_reset();
        mix_break=all_layers_break=false;mdma_session_muted=false;
        before_break=GROOVE_ALL;qa_source=qa_running=groove_enabled=groove_sounding=0;
        vocal_typing=false;glo_held=fx_picker=false;
        save_probe_boot();groove_autosave_boot();
        /* The reported sequence: play, generate via GLO, repeat to capacity. */
        for(unsigned c=FACTORY_COUNT;c<targets[scenario];++c){
            page=PAGE_HOME;
            if(scenario==2 && c==CITY_COUNT-1){
                fm1_ms+=AUTOSAVE_SILENCE_MS;
                groove_autosave();
                assert(background_save && mdma_store_pending(&groove_store));
            }
            assert(panel_key(25) && qa_ready_mask==GROOVE_ALL);
            page=PAGE_GLO;global_row=GLO_CREATE;global_confirmation=0;
            press(BTN_OCT_UP);release(BTN_OCT_UP);
            press(BTN_OCT_UP);release(BTN_OCT_UP);
            assert(page==PAGE_HOME && city_count==c+1 && active_city==c);
            assert(!qa_ready_mask && !groove_enabled);
        }
        assert(city_count==targets[scenario]);
        uint8_t staged[GROOVE_RECORD];
        if(scenario==2)memcpy(staged,groove_store.stage,sizeof staged);
        /* Test each instrument on each documented stage context. */
        for(unsigned p=0;p<sizeof stage_pages/sizeof stage_pages[0];++p){
            for(unsigned k=0;k<LAYER_COUNT;++k){
                const unsigned i=(4+k)%LAYER_COUNT;
                page=stage_pages[p];
                panel_set_layers(0);mix_break=all_layers_break=false;
                mdma_session_muted=false;before_break=GROOVE_ALL;
                assert(panel_key(25) && qa_ready_mask==GROOVE_ALL);
                creative_mock_ready=true;creative_mock_state=CREATIVE_LOOP;
                sample_pattern.solo=1;
                vocal_beat_on=true;
                assert(panel_key(25) && !qa_ready_mask && !groove_enabled);
                assert(mix_break && all_layers_break && mdma_session_muted);
                assert(!panel_all_layers_on());
                const unsigned l=layer_order[i],bit=1u<<l;
                const unsigned volume=panel_mix[active_city][l][MIX_VOL];
                if(scenario==1){
                    panel_mix[active_city][l][MIX_VOL]=0;
                    assert(panel_key(layer_keys[i]));
                    assert(!qa_ready_mask && all_layers_break && mdma_session_muted);
                    assert(before_break==GROOVE_ALL);
                    panel_mix[active_city][l][MIX_VOL]=volume;
                }
                assert(panel_key(layer_keys[i]));
                assert(qa_ready_mask==bit && groove_enabled==bit);
                assert(!mix_break && !all_layers_break && panel_all_layers_on());
                /* Starting one synth must not resume or stop active
                 * Vocal/Sample. Their session mute remains in force. */
                assert(mdma_session_muted && vocal_beat_on && creative_ready());
                assert(creative_state()==CREATIVE_LOOP && sample_pattern.solo);
                const unsigned j=(i+1)%LAYER_COUNT,other=1u<<layer_order[j];
                assert(panel_key(layer_keys[j]) && qa_ready_mask==(bit|other));
                assert(panel_key(layer_keys[j]) && qa_ready_mask==bit);
                assert(panel_key(25) && !qa_ready_mask && all_layers_break);
                assert(before_break==bit && mdma_session_muted);
                assert(panel_key(25) && qa_ready_mask==bit && !mdma_session_muted);
                assert(!all_layers_break && panel_all_layers_on());
                assert(vocal_beat_on && creative_state()==CREATIVE_LOOP && sample_pattern.solo);
                creative_action(CREATIVE_LIVE);vocal_beat_on=false;
            }
        }
        /* Other pages and PLAY continue editing the recall mask while
         * muted. The subsequent explicit OP11 recalls that mask. */
        page=PAGE_HOME;panel_set_layers(GROOVE_ALL);
        assert(panel_key(25) && all_layers_break);
        page=PAGE_EDIT;
        assert(panel_key(20));
        unsigned recall=GROOVE_ALL^(1u<<layer_order[4]);
        assert(before_break==recall && !qa_ready_mask && all_layers_break);
        page=PAGE_HOME;press(BTN_PLAY);release(BTN_PLAY);
        const unsigned pair=GROOVE_DRUMS|GROOVE_BASS;
        recall=recall&pair?recall&~pair:recall|pair;
        assert(before_break==recall && !qa_ready_mask && all_layers_break);
        assert(panel_key(25) && qa_ready_mask==recall && !mdma_session_muted);
        /* External-clock users arm the requested bit, but do not start
         * the sequencer before clock transport is running. */
        qa_source=1;qa_running=0;panel_set_layers(GROOVE_ALL);
        assert(panel_key(25) && all_layers_break);
        assert(panel_key(20) && qa_ready_mask==(1u<<layer_order[4]));
        assert(!groove_enabled && !all_layers_break && mdma_session_muted && panel_all_layers_on());
        assert(panel_key(25) && !qa_ready_mask && all_layers_break);
        assert(panel_key(25) && qa_ready_mask==(1u<<layer_order[4]) && !groove_enabled);
        assert(!mdma_session_muted);
        qa_source=0;panel_set_layers(0);groove_sounding=0;
        if(scenario==2){
            assert(background_save && mdma_store_pending(&groove_store));
            assert(!memcmp(staged,groove_store.stage,sizeof staged));
            finish_write();
        }
    }
    puts("OP11 direct stage layer escape: 3/8 cities, autosave, all instrument keys, session mute/recall, zero volume and external clock passed");
}

int main(void)
{
    memset(flash,255,sizeof flash);
    panel_defaults();
    save_probe_boot();groove_autosave_boot();
    assert(project_mode && live_expand && !autosave_suspended && !erases);
    for(unsigned i=0;i<CITY_COUNT;i++){
        if(i>=FACTORY_COUNT)city_recipe[i]=i-FACTORY_COUNT+1;
        panel_reset_city(i);
        city_swing[i]=(uint8_t)(3+i*5);
        tempo_manual[i]=(uint8_t)(i&1u);
    }
    city_count=CITY_COUNT;
    active_city=7;
    for(unsigned i=0;i<16;i++)assert(shape_set(step_key(i%8,0,0,i),0,1));
    uint8_t legacy[GROOVE_RECORD],wire[GROOVE_RECORD],again[GROOVE_RECORD];
    groove_encode(legacy);
    assert(request_city_write(0,legacy,sizeof legacy));finish_write();
    assert(request_city_write(2,legacy,sizeof legacy));finish_write();
    unsigned initial=erases;
    save_probe_boot();groove_autosave_boot();
    assert(autosave_suspended==AUTO_NEW_PROJECT && project_mode && live_expand);
    assert(active_city==7 && city_count==8 && !extra_steps());
    for(unsigned i=0;i<CITY_COUNT;i++)
        assert(city_swing[i]==3+i*5 && tempo_manual[i]==(i&1u));
    ++groove_edits[0].bpm;
    fm1_ms+=60000;groove_autosave();
    assert(!mdma_store_pending(&groove_store) && erases==initial);
    page=PAGE_SAVE;save_row=SAVE_MAIN;enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(!save_current_city && !save_confirm);
    save_current_city=true;save_probe_poll(true);
    assert(!mdma_store_pending(&groove_store) && erases==initial);
    save_probe_boot();groove_autosave_boot();
    assert(groove_edits[0].bpm==legacy[8] && autosave_suspended==AUTO_NEW_PROJECT);
    save_kind=2;save_probe_poll(true);finish_write();
    assert(autosave_suspended==AUTO_NEW_PROJECT && !memcmp(flash+MDMA_STORE_HEADER,legacy,sizeof legacy));
    save_kind=0;
    for(unsigned i=16;i<64;i++)assert(shape_set(step_key(i%8,0,i/16,i%16),0,1));
    studio[DUCK_DEPTH]=75;cents[2]=-37;scene_mutes[0]=70;
    routes[1][3]=(ModRoute){MOD_HOLD,MOD_PITCH,-16,2};
    assert(project_encode(wire) && project_load(wire,sizeof wire,false));
    assert(!memcmp(project_work,legacy,sizeof legacy));
    save_probe_poll(true);finish_write();
    assert(!autosave_suspended);
    active_city=0;studio[DUCK_DEPTH]=1;clear_live_steps();
    save_probe_boot();
    assert(active_city==7 && mod_mask==2 && studio[DUCK_DEPTH]==75 && extra_steps()==48);
    assert(project_encode(again) && !memcmp(wire,again,sizeof wire));
    for(unsigned i=0;i<CITY_COUNT;i++)
        assert(city_swing[i]==3+i*5 && tempo_manual[i]==(i&1u));
    panel_reset_city(1);
    assert(city_swing[1]==14 && !tempo_manual[1] && city_swing[0]==3);
    assert(project_load(wire,sizeof wire,true) && city_swing[1]==8 && tempo_manual[1]);
    uint32_t fingerprint=autosave_fingerprint(again);
    uint8_t extended[GROOVE_RECORD];
    studio[PHRASE_MODE]=1;studio[PLUCK_REPLY]=87;
    assert(project_encode(extended) && autosave_fingerprint(again)!=fingerprint);
    assert(project_load(wire,sizeof wire,true) && !studio[PHRASE_MODE] && !studio[PLUCK_REPLY]);
    assert(project_load(extended,sizeof extended,true) && studio[PHRASE_MODE]==1 && studio[PLUCK_REPLY]==87);
    assert(project_load(wire,sizeof wire,true) && project_encode(again) && !memcmp(again,wire,sizeof wire));
    page=PAGE_LAB;lab_tab=LAB_STUDIO;studio_page=PHRASE_MODE/4;
    enc[ENC_KNOB1]=5;panel_scan_knobs();
    assert(studio[PHRASE_MODE]==5 && autosave_suspended==AUTO_NEW_PROJECT);
    assert(project_encode(extended) && project_load(extended,sizeof extended,true));
    assert(studio[PHRASE_MODE]==5 && extra_steps()==48);
    assert(project_load(wire,sizeof wire,true) && !studio[PHRASE_MODE]);
    ++city_ghost_time_q12[7];
    assert(fingerprint==autosave_fingerprint(again));
    groove_edits[7].bpm=92;
    ++groove_edits[0].bpm;
    studio[DUCK_DEPTH]=99;
    assert(save_merge_city(again) && project_load(again,sizeof again,true));
    assert(groove_edits[7].bpm==92 && groove_edits[0].bpm==legacy[8] && studio[DUCK_DEPTH]==75);
    assert(point_restore(2) && groove_edits[7].bpm==legacy[8+7*GROOVE_CITY_BYTES]);
    assert(extra_steps()==42);
    assert(project_load(wire,sizeof wire,true));
    panel_delete_city();
    assert(city_count==7 && extra_steps()==42);
    const unsigned saved_erases=erases;
    assert(point_restore(2) && city_count==8 && active_city==7);
    assert(city_recipe[7]==legacy[8+7*GROOVE_CITY_BYTES+GROOVE_V4_CITY]);
    assert(groove_edits[7].bpm==legacy[8+7*GROOVE_CITY_BYTES] && extra_steps()==42);
    assert(erases==saved_erases);
    panel_delete_city();
    assert(city_count==7);
    assert(project_unpack(project_work,wire));
    project_work[P_STUDIO+XY_PATH]=6;
    assert(project_pack(again,project_work) && !project_load(again,sizeof again,true));
    assert(city_count==7);
    assert(project_unpack(project_work,wire));
    memcpy(project_work+SHAPE_START+63*6,project_work+SHAPE_START,6);
    assert(project_pack(again,project_work) && !project_load(again,sizeof again,false));
    /* 4 magic + 4,023 literals + 32 literal tags + 5 zero tags = 4,064.
     * The optional eight bytes fit exactly, then fail on one extra literal. */
    memset(project_work,0,PROJECT_BYTES);
    memset(project_work,1,4023);
    project_work[P_PHRASE]=1;
    assert(project_pack(again,project_work));
    assert(get32(again+GROOVE_RECORD-8)==PHRASE_MAGIC);
    assert(project_unpack(project_work,again) && project_work[P_PHRASE]==1);
    project_work[4023]=1;
    assert(!project_pack(again,project_work));
    project_work[P_PHRASE]=0;
    assert(project_pack(again,project_work));
    put32(again+GROOVE_RECORD-7,PHRASE_MAGIC);
    assert(!project_unpack(project_work,again));
    /* A PHR2 record fits with four fewer literal bytes. */
    memset(project_work,0,PROJECT_BYTES);
    memset(project_work,1,4019);
    project_work[P_BASS]=2;
    assert(project_pack(again,project_work));
    assert(get32(again+GROOVE_RECORD-12)==BASS_MAGIC);
    assert(project_unpack(project_work,again) && project_work[P_BASS]==2);
    project_work[4019]=1;
    assert(!project_pack(again,project_work));
    project_work[P_BASS]=0;
    assert(project_pack(again,project_work));
    put32(again+GROOVE_RECORD-11,BASS_MAGIC);
    assert(!project_unpack(project_work,again));
    memset(project_work,1,PROJECT_BYTES);
    assert(!project_pack(again,project_work));
    wire[GROOVE_RECORD-1]=1;
    assert(!request_city_write(0,wire,sizeof wire));
    assert(project_load(legacy,sizeof legacy,true) && !project_mode && !extra_steps());
    assert(project_encode(again) && !memcmp(legacy,again,sizeof legacy));
    /* Reproduce SAVE CURRENT CITY -> GLO RESET ALL on the device. A
     * previous all-city hash can equal the reset image, even though the
     * single-city write changed flash since that hash was taken. */
    panel_defaults();memset(flash,255,sizeof flash);save_probe_boot();
    reset_all_cities=true;panel_factory_reset();groove_autosave_boot();
    save_kind=save_action=0;
    save_probe_poll(true);finish_write();
    groove_edits[0].bpm=148;save_current_city=true;
    save_probe_poll(true);finish_write();assert(autosave_suspended==AUTO_CITY_ONLY);
    unsigned before=erases;
    reset_all_cities=false;panel_factory_reset();
    assert(autosave_suspended && erases==before);
    reset_all_cities=true;fm1_ms=71000;panel_factory_reset();
    assert(!autosave_suspended && erases==before && !save_current_city);
    fm1_ms+=AUTOSAVE_SILENCE_MS-1;groove_autosave();assert(!mdma_store_pending(&groove_store));
    ++fm1_ms;groove_autosave();assert(mdma_store_pending(&groove_store));
    finish_write();save_probe_boot();
    assert(erases==before+1 && groove_edits[0].bpm==132 && city_count==FACTORY_COUNT);
    page=PAGE_LAB;lab_tab=LAB_STUDIO;studio_page=PHRASE_MODE/4;
    enc[ENC_KNOB1]=4;panel_scan_knobs();
    panel_factory_reset();fm1_ms+=60000;groove_autosave();
    assert(autosave_suspended==AUTO_NEW_PROJECT && !mdma_store_pending(&groove_store));
    /* Activating a City cycle in an existing MGR7 set needs a full
     * project save. Saving just a city cannot waive that requirement. */
    save_current_city=false;
    save_probe_poll(true);finish_write();
    assert(!autosave_suspended && project_mode);
    page=PAGE_LAB;lab_tab=LAB_STUDIO;studio_page=BASS_CYCLE/4;
    enc[ENC_KNOB1]=4;panel_scan_knobs();
    assert(studio[BASS_CYCLE]>=4 && autosave_suspended==AUTO_NEW_PROJECT);
    save_current_city=true;
    save_probe_poll(true);finish_write();
    assert(!strcmp(panel_notice,"CITY SAVED"));
    unsigned saved_city_erases=erases;
    panel_factory_reset();fm1_ms+=60000;groove_autosave();
    assert(autosave_suspended==AUTO_NEW_PROJECT && !mdma_store_pending(&groove_store));
    assert(erases==saved_city_erases && !save_current_city);
    save_probe_poll(true);finish_write();
    assert(!autosave_suspended && erases==saved_city_erases+1);
    save_probe_boot();assert(project_mode && studio[BASS_CYCLE]>=4);

    /* A write staged while idle can finish after a format change.
     * Its older snapshot cannot authorize the newly selected format. */
    assert(project_load(legacy,sizeof legacy,true));
    groove_autosave_boot();
    groove_edits[0].bpm=151;
    fm1_ms+=AUTOSAVE_SILENCE_MS;
    groove_autosave();
    assert(background_save && mdma_store_pending(&groove_store));
    save_probe_poll(false);
    assert(groove_store.phase==S_PROGRAM);
    page=PAGE_SAVE;save_confirm=true;
    assert(!panel_buttons(1u<<BTN_OCT_UP,0) && !save_confirm);
    assert(!strcmp(panel_notice,"AUTOSAVE BUSY. STOP PLAYBACK"));
    page=PAGE_LAB;lab_tab=LAB_SYSTEM;enc[ENC_KNOB2]=1;panel_scan_knobs();
    assert(autosave_suspended==AUTO_NEW_PROJECT);
    finish_write();
    assert(autosave_suspended==AUTO_NEW_PROJECT);
    unsigned written=erases;
    fm1_ms+=60000;groove_autosave();
    assert(!mdma_store_pending(&groove_store) && erases==written);
    assert(mdma_store_load(&groove_store,0,wire,sizeof wire,0) && get32(wire)!=PROJECT_MAGIC);

    /* A failed post-commit read must lock only the affected slot.
     * A later idle timeout must never erase its other copy. */
    for(unsigned k=0;k<=2;k+=2){
        save_kind=k;save_action=0;save_current_city=false;
        save_probe_poll(true);
        for(unsigned n=0;n<30 && groove_store.phase!=S_COMMIT;++n)save_probe_poll(false);
        assert(groove_store.phase==S_COMMIT);
        groove_store.flash.read=fail_read;
        save_probe_poll(false);
        groove_store.flash.read=groove_read;
        assert(!strcmp(panel_notice,"SAVE VERIFY FAIL"));
        assert(!groove_save_ready && (k?!point_available[2]:point_available[2]));
        assert(autosave_suspended==AUTO_NEW_PROJECT);
        written=erases;
        save_probe_poll(true);finish_write();
        assert(!strcmp(panel_notice,"SAVE BLOCKED") && erases==written);
    }
    save_probe_boot();
    assert(groove_save_ready && project_mode && point_available[2] && point_present[2]);
    save_kind=0;

    /* Boot and restore must choose the same valid backup in either order.
     * Simulate a committed, CRC-correct but semantically invalid city. */
    for(unsigned reverse=0;reverse<2;++reverse){
        memset(flash,255,sizeof flash);
        assert(project_load(legacy,sizeof legacy,true));
        save_probe_boot();
        assert(request_city_write(2,legacy,GROOVE_RECORD));finish_write();
        uint8_t *good=flash+2*8192;
        uint8_t *bad=good+4096;
        memcpy(bad,good,4096);
        put32(bad+8,2);
        bad[MDMA_STORE_HEADER+4]=CITY_COUNT;
        put32(bad+16,mdma_crc32(bad+MDMA_STORE_HEADER,GROOVE_RECORD));
        if(reverse){
            for(unsigned i=0;i<4096;++i){
                uint8_t swap=good[i];good[i]=bad[i];bad[i]=swap;
            }
        }
        save_probe_boot();
        const unsigned prior=erases;
        assert(!point_available[2] && point_present[2]);
        groove_edits[7].bpm=91;
        assert(point_restore(2) && groove_edits[7].bpm==legacy[8+7*GROOVE_CITY_BYTES]);
        assert(erases==prior && !mdma_store_pending(&groove_store));
        flash_ok=false;save_probe_boot();
        assert(!groove_save_ready && !point_available[2] && !point_present[2] && !point_restore(2));
        flash_ok=true;
    }
    puts("Reset resumes city autosave after silence without migrating a pending project");
    session_save_round_trip();
    city_generation_during_autosave();
    op11_stage_layer_escape();
    puts("MGR7 migration, eight cities, 64 edits, POINT, boot, partial save, invalid records and downgrade passed");
    return 0;
}
