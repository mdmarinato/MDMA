#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define MDMA_PANEL_LCD
#define FM1_TICKS_PER_US 24
static uint32_t simulated_ticks_per_read=100;
static uint32_t fm1_ticks(void){static uint32_t t;return t+=simulated_ticks_per_read;}
#define FL_IN(a,n,lo,hi) ((a)>=(lo) && (a)<=(hi) && (n)<=(hi)-(a))
#define FL_GUARD(a,n) (FL_IN(a,n,0xB1000u,0xB3000u)||FL_IN(a,n,0xF4000u,0xFC000u))
#define FONT_S 0
#define C_OFF 0
#define LEAD_CUTOFF_LAST 32
#define LEAD_CUTOFF_DEFAULT 14
static bool flash_ok=true;
static struct {uint32_t notes;} fm1_in;
static uint8_t flash[40960];
static unsigned erases;
static char shown[32];
static int32_t lead_cutoff_position=14;
static void lead_cutoff_turn(int32_t delta){lead_cutoff_position+=delta;}
static int st_read(uint32_t a,void*p,uint32_t n){assert(FL_GUARD(a,n));memcpy(p,flash+(a>=0xF4000u?a-0xF4000u+8192u:a-0xB1000u),n);return 0;}
static int fl_write(uint32_t a,const void*p,uint32_t n){assert(FL_GUARD(a,n));for(uint32_t i=0;i<n;i++)flash[(a>=0xF4000u?a-0xF4000u+8192u:a-0xB1000u)+i]&=((const uint8_t*)p)[i];return 0;}
static int fl_erase4k(uint32_t a,uint32_t*t){assert(FL_GUARD(a,4096u));*t=0;memset(flash+(a>=0xF4000u?a-0xF4000u+8192u:a-0xB1000u),255,4096);++erases;return 0;}
enum { BTN_HOME, BTN_PLAY, BTN_FX, BTN_SEQ, BTN_EDIT, BTN_LFO, BTN_ENV, BTN_ARP, BTN_SAVE, BTN_REC, BTN_OCT_UP, BTN_OCT_DOWN, BTN_SEL, BTN_GLO };
enum { ENC_SELECT, ENC_ALGORITHM, ENC_PRESETS, ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4 };
static int32_t enc[8];
static int32_t fm1_enc_take(unsigned e){int32_t v=enc[e];enc[e]=0;return v;}
static uint32_t fm1_ms;
static volatile uint32_t mdma_audio_max_ticks;
static uint16_t cv_px[240*240];
static unsigned cv_w=240,cv_h=240; static int cv_oy;
#define RGB(r,g,b) ((uint16_t)((((r)>>3)<<11)|(((g)>>2)<<5)|((b)>>3)))
#define C_WHITE 0xffff
#define C_BLACK 0
static void cv_rect(int x,int y,int w,int h,uint16_t c){(void)x;(void)y;(void)w;(void)h;(void)c;}
static void cv_pset(int x,int y,uint16_t c){(void)x;(void)y;(void)c;}
static void cv_line(int a,int b,int c,int d,uint16_t e){(void)a;(void)b;(void)c;(void)d;(void)e;}
static void cv_begin(int w,int h,uint16_t c){cv_w=w;cv_h=h;(void)c;}
static void cv_blit(int x,int y){(void)x;(void)y;}
static void lcd_blit(int x,int y,int w,int h,uint16_t*p){(void)x;(void)y;(void)w;(void)h;(void)p;}
static volatile int32_t master_q12=2048;static unsigned qa_clock_count;

#include "mdma_groove.c"
static bool quiet(void){return !groove_enabled && !groove_sounding;}
#define draw_text_box(x,y,w,f,t,c,a) snprintf(shown,sizeof shown,"%s",t)
#include "mdma_save_probe.c"
#include "mdma_panel.c"

static void press(unsigned button){panel_buttons(1u<<button,0);}
static void release(unsigned button){panel_buttons(0,1u<<button);}

static void transfer(unsigned button)
{
    const unsigned layer=seq_layer;
    press(BTN_SEQ);panel_seq();
    press(button);release(button);release(BTN_SEQ);
    assert(page==PAGE_SEQ && layer==seq_layer && !seq_held);
}

static void test_pattern_transfer(void)
{
    page=PAGE_SEQ;seq_layer=0;active_city=0;held_seq_step=16;
    groove_enabled=GROOVE_ALL;qa_source=0;
    project_mode=live_expand=true;
    history_at=history_len=0;draft.ready=draft.preview=false;
    memset(step_shapes,0,sizeof step_shapes);
    for(unsigned i=0;i<FACTORY_COUNT;i++)panel_reset_city(i);
    transfer(BTN_OCT_UP);
    assert(!history_at && !strcmp(panel_event,"COPY A PATTERN FIRST"));
    /* Copy a displayed draft, then write the actual hits over a different
     * city, origin, variation and scene. Local dynamics must not move. */
    const GroovePattern *src=&groove_patterns[0][0][0];
    select_scene(0,0);
    draft.city=draft.slot=0;draft.ready=true;
    uint16_t hits[6];
    for(unsigned l=0;l<6;l++){
        hits[l]=(uint16_t)(0x8421u+l);
        draft.mask[l]=src->hit[l]^hits[l];
    }
    transfer(BTN_OCT_DOWN);
    transfer(BTN_OCT_UP);
    assert(draft.ready && !history_at && !strcmp(panel_event,"KEEP OR CANCEL NEW RHYTHM"));
    panel_draft(1,-1);
    city_select(1,false);select_scene(1,2);
    layer_origin[1][0]=2;layer_variation[1][0]=7;
    const unsigned slot=seq_current_slot();
    const GroovePattern *dest=&groove_patterns[2][2][7];
    assert(shape_set(step_key(1,slot,4,8),0,7));
    assert(rule_edit(rule_key(1,slot,4,8),0,-70));
    assert(shape_set(lock_key(1,slot,8),1,-6));
    StepShape before[LIVE_CAP];memcpy(before,step_shapes,sizeof before);
    transfer(BTN_OCT_UP);
    assert(history_at==1 && !memcmp(before,step_shapes,sizeof before));
    for(unsigned l=0;l<6;l++)assert((dest->hit[l]^drum_edit_mask(1,l,slot))==hits[l]);
    transfer(BTN_OCT_UP);assert(history_at==1);
    press(BTN_REC);
    for(unsigned l=0;l<6;l++)assert(!drum_edit_mask(1,l,slot));
    press(BTN_SEL);
    for(unsigned l=0;l<6;l++)assert((dest->hit[l]^drum_edit_mask(1,l,slot))==hits[l]);
    seq_layer=4;transfer(BTN_OCT_DOWN);
    assert(!strcmp(panel_event,"DRONE HAS NO PATTERN"));
    seq_layer=1;transfer(BTN_OCT_UP);
    assert(!strcmp(panel_event,"SELECT DRUMS") && history_at==1);
    /* A melody can replace its own last group even with all 64 records
     * occupied. Adding one more group must leave every byte unchanged. */
    city_select(0,false);
    assert(melody_write(0,1,0,0,41) && melody_write(0,1,0,1,STEP_REST));
    assert(melody_write(0,1,0,2,STEP_TIE));
    transfer(BTN_OCT_DOWN);
    city_select(2,false);seq_layer=5;layer_variation[2][5]=6;
    assert(melody_write(2,5,6,15,83));
    for(unsigned i=0;shape_index(0)>=0;i++)assert(shape_set(step_key(0,0,i/16,i%16),0,2));
    memcpy(before,step_shapes,sizeof before);
    transfer(BTN_OCT_UP);
    for(unsigned t=0;t<16;t++)assert(melody_value(2,5,6,t)==melody_value(0,1,0,t));
    press(BTN_REC);assert(!memcmp(before,step_shapes,sizeof before));
    press(BTN_SEL);assert(melody_value(2,5,6,0)==41 && !melody_value(2,5,6,15));
    seq_layer=3;
    memcpy(before,step_shapes,sizeof before);
    transfer(BTN_OCT_UP);
    assert(!memcmp(before,step_shapes,sizeof before) && history_at==2 && history_len==2);
    assert(!strcmp(panel_event,"FULL / CLEAR STEP EDITS FIRST"));
    /* The compressed sector can fill before the sparse pool. */
    city_count=CITY_COUNT;
    for(unsigned c=0;c<CITY_COUNT;c++){
        if(c>=FACTORY_COUNT)city_recipe[c]=c-FACTORY_COUNT+1;
        panel_reset_city(c);
        memset(panel_fx[c],63,sizeof panel_fx[c]);
        for(unsigned s=0;s<32;s++){
            panel_kick[c][s]=0xa55a;
            for(unsigned l=0;l<5;l++)panel_drum[c][l][s]=0x55aa;
        }
    }
    for(unsigned i=0;i<LIVE_CAP-1;i++)
        step_shapes[i]=(StepShape){step_key(2,0,i/16,i%16),{1,2,3,4}};
    capture_project(project_work);
    assert(project_apply(project_work,false) && !project_pack(stored_rows,project_work));
    memcpy(before,step_shapes,sizeof before);
    transfer(BTN_OCT_UP);
    assert(!memcmp(before,step_shapes,sizeof before) && history_at==2);
    assert(!strcmp(panel_event,"PROJECT FULL / SIMPLIFY EDITS"));
    assert(groove_enabled==GROOVE_ALL);
    puts("SEQ transfers: six lanes, notes, rests, ties, auto, history and capacity passed");
}

static void test_city_downbeat_tempo(void)
{
    for(unsigned external=0;external<2;++external){
        active_city=playing_city=0;
        queued_city=1;
        qa_source=qa_running=external;
        qa_external_bpm=120;
        qa_ticks=1;
        ++qa_start_serial;
        groove_edits[0].bpm=100;
        groove_edits[1].bpm=150;
        city_swing[0]=0;
        city_swing[1]=20;
        groove_enabled=GROOVE_DRUMS;
        groove_step=groove_remaining=0;
        groove_publish();
        int32_t frame[2]={0};
        groove_audio(frame,1,false);
        assert(playing_city==1 && active_city==0);
        const unsigned period=661500u/(external?120u:150u);
        assert(groove_remaining==period+period/5-!external);
        assert(groove_edits[0].bpm==100 && groove_edits[1].bpm==150);
    }
}

int main(void){
    panel_defaults();groove_publish();
    page=PAGE_HOME;selected_layer=1;qa_ready_mask=63;

    /* Switch drum scenes with the black keys and verify that layer variations survive a round trip. */
    assert(city_ghost_grid[0]);
    panel_key(3);assert(layer_variation[0][1]==0);
    enc[ENC_ALGORITHM]=3;panel_scan_knobs();
    selected_layer=3;enc[ENC_ALGORITHM]=2;panel_scan_knobs();
    panel_key(5);assert(layer_variation[0][1]==3 && layer_variation[0][3]==2);
    panel_key(8);assert(layer_variation[0][1]==3);
    uint8_t saved[GROOVE_RECORD];groove_encode(saved);
    memset(layer_variation[0],0,sizeof layer_variation[0]);
    assert(groove_decode(saved,sizeof saved,true));
    panel_key(3);assert(layer_variation[0][1]==3 && layer_variation[0][3]==2);
    page=PAGE_HOME;press(BTN_EDIT);press(BTN_FX);release(BTN_FX);release(BTN_EDIT);assert(page==PAGE_EDIT && edit_row==0);
    panel_select_layer(3);
    enc[ENC_SELECT]=3;panel_scan_knobs();assert(edit_row==3);
    const uint32_t lead_edit_before=city_lead_home[0];
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();
    assert(city_lead_home[0]==(lead_edit_before ^ (1u << (24u+LEAD_EDIT_RATE))));
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(city_lead_home[0]==lead_edit_before);
    assert(city_ghost_grid[0]);
    page=PAGE_HOME;selected_layer=1;
    for(unsigned scene=0;scene<4;++scene){
        int previous=-1;bool up=false,down=false;
        for(unsigned step=0;step<64;++step){
            int note=scene_lead_note(0,scene,scene,step,true);
            if(previous>=0){up|=note>previous;down|=note<previous;}
            previous=note;
        }
        assert(up && down);
    }

    for(unsigned layer=1;layer<=3;layer+=2){
        selected_layer=layer;
        for(unsigned gap=120;gap<=2000;gap+=1880){
            press(BTN_EDIT);press(BTN_FX);release(BTN_FX);release(BTN_EDIT);assert(page==PAGE_EDIT);
            fm1_ms+=gap;
            press(BTN_EDIT);release(BTN_EDIT);assert(page==PAGE_HOME);
        }
    }
    /* Previously saved melodic steps still survive an MGR6 round trip. */
    assert(melody_write(0,1,3,0,48) && melody_write(0,1,3,15,STEP_TIE));
    groove_encode(saved);memset(step_shapes,0,sizeof step_shapes);
    assert(groove_decode(saved,sizeof saved,true));
    assert(melody_value(0,1,3,0)==48 && melody_value(0,1,3,15)==STEP_TIE);
    selected_layer=1;
    /* Opening ARP leaves the mixer untouched. */
    press(BTN_ARP);assert(page==PAGE_PERF && qa_ready_mask==63 && selected_layer==1);

    /* In EDIT, OCT buttons select layers in LIST order and leave the tempo unchanged. */
    page=PAGE_EDIT;selected_layer=1;
    const unsigned bpm=groove_edits[active_city].bpm;
    press(BTN_OCT_UP);assert(selected_layer==4);
    press(BTN_OCT_UP);assert(selected_layer==2);
    press(BTN_OCT_DOWN);assert(selected_layer==4);
    press(BTN_OCT_DOWN);assert(selected_layer==1);
    press(BTN_OCT_DOWN);assert(selected_layer==0);
    press(BTN_OCT_DOWN);assert(editor_post==POST_SAMPLE+1);panel_edit();
    press(BTN_OCT_DOWN);assert(editor_post==POST_VOCAL+1);panel_edit();
    press(BTN_OCT_DOWN);assert(!editor_post && selected_layer==5);
    release(BTN_OCT_DOWN);fm1_ms+=4000;press(BTN_OCT_UP);release(BTN_OCT_UP);
    assert(groove_edits[active_city].bpm==bpm && tempo_direction==0 && page==PAGE_EDIT);
    /* Outside EDIT the OCT buttons still change the tempo. */
    page=PAGE_HOME;fm1_ms+=1000;press(BTN_OCT_UP);fm1_ms+=100;release(BTN_OCT_UP);
    assert(groove_edits[active_city].bpm==bpm+1);
    groove_edits[active_city].bpm=(uint8_t)bpm;
    /* Interrupted tempo bends must not leak into SAVE or another strip. */
    for(unsigned manual=0;manual<2;manual++)for(unsigned save=0;save<2;save++){
        page=PAGE_HOME;knob_bank=BANK_MIX;tempo_manual[active_city]=manual;
        groove_edits[active_city].bpm=120;
        press(BTN_OCT_UP);fm1_ms+=1750;panel_buttons(0,0);
        assert(groove_edits[active_city].bpm==180);
        if(save)press(BTN_SAVE);
        else {enc[ENC_SELECT]=1;panel_scan_knobs();}
        release(BTN_OCT_UP);
        assert(!tempo_direction && groove_edits[active_city].bpm==(manual?180:120));
    }
    page=PAGE_HOME;tempo_manual[active_city]=0;groove_edits[active_city].bpm=(uint8_t)bpm;
    /* Solo and mute are momentary on HOME, STAGE and MIX only. */
    selected_layer=1;
    for(unsigned p=0;p<3;++p){
        page=p==0?PAGE_HOME:p==1?PAGE_STAGE:PAGE_MIX;
        press(BTN_LFO);assert(listen_mask==63u);fm1_ms+=230;panel_buttons(0,0);assert(listen_mask==2u);release(BTN_LFO);assert(listen_mask==63u);
        press(BTN_ENV);assert(listen_mask==63u);fm1_ms+=230;panel_buttons(0,0);assert(listen_mask==(63u^2u));release(BTN_ENV);assert(listen_mask==63u);
    }
    page=PAGE_EDIT;press(BTN_LFO);assert(listen_mask==63u);release(BTN_LFO);
    page=PAGE_HOME;press(BTN_LFO);assert(listen_mask==63u);fm1_ms+=230;panel_buttons(0,0);assert(listen_mask==2u);page=PAGE_FX;panel_buttons(0,0);assert(listen_mask==63u);
    release(BTN_LFO);

    /* Help is read-only for a held listen gesture, including key-up
     * while the overlay owns the buttons. A real navigation cancels it. */
    for(unsigned p=0;p<3;++p)for(unsigned mute=0;mute<2;++mute){
        const unsigned mix=p==0?PAGE_HOME:p==1?PAGE_STAGE:PAGE_MIX;
        const unsigned key=mute?BTN_ENV:BTN_LFO;
        const unsigned mask=mute?(63u^2u):2u;
        page=mix;selected_layer=1;knob_bank=BANK_MIX;
        for(unsigned first=0;first<2;++first){
            press(key);fm1_ms+=230;panel_buttons(0,0);assert(listen_mask==mask);
            press(BTN_GLO);assert(listen_mask==mask && page==mix);
            fm1_ms+=HELP_HOLD_MS+1;panel_buttons(0,0);
            assert(listen_mask==mask && page==mix);
            if(first){
                release(key);assert(listen_mask==63u && knob_bank==BANK_MIX);
                release(BTN_GLO);
            }else{
                release(BTN_GLO);assert(listen_mask==mask && page==mix);
                release(key);
            }
            assert(listen_mask==63u && page==mix && knob_bank==BANK_MIX);
        }
    }
    page=PAGE_HOME;press(BTN_LFO);fm1_ms+=230;panel_buttons(0,0);
    press(BTN_GLO);fm1_ms+=100;release(BTN_GLO);
    assert(page==PAGE_GLO && listen_mask==63u);
    release(BTN_LFO);glo_tapped=false;
    page=PAGE_HOME;press(BTN_LFO);press(BTN_GLO);release(BTN_LFO);
    fm1_ms+=HELP_HOLD_MS+1;release(BTN_GLO);
    assert(page==PAGE_HOME && listen_mask==63u && knob_bank==BANK_MIX);

    /* A sounding Live FX continues under Help. Its owner still has
     * to be able to end it, even if both release edges arrive together. */
    for(unsigned mode=0;mode<4;++mode){
        page=PAGE_HOME;knob_bank=BANK_MIX;
        press(BTN_FX);fm1_ms+=LIVE_FX_HOLD_MS+1;panel_buttons(0,0);
        enc[ENC_KNOB1]=-9;panel_scan_knobs();
        const int fx=live_gesture[0];
        assert(fx<0 && fx_held && gesture_active);
        press(BTN_GLO);assert(fx_held && gesture_active && live_gesture[0]==fx);
        fm1_ms+=HELP_HOLD_MS+1;panel_buttons(0,0);
        enc[ENC_KNOB1]=12;enc[ENC_SELECT]=1;panel_scan_knobs();
        assert(gesture_active && !fx_picker && live_gesture[0]==fx);
        if(mode==0){
            release(BTN_GLO);assert(gesture_active && fx_held && page==PAGE_HOME);
            release(BTN_FX);
        }else if(mode==1){
            release(BTN_FX);assert(glo_held && !gesture_active && !fx_held);
            release(BTN_GLO);
        }else if(mode==2){
            panel_buttons(0,(1u<<BTN_GLO)|(1u<<BTN_FX));
        }else{
            press(BTN_HOME);assert(page==PAGE_ADVANCED && advanced_row==ADV_RADIO);
            release(BTN_HOME);release(BTN_GLO);release(BTN_FX);
            page=PAGE_HOME;
        }
        assert(!gesture_active && !fx_held && !glo_held && !live_gesture[0] && knob_bank==BANK_MIX);
    }
    /* A picker that hasn't sounded must not be confirmed via FX-up in Help. */
    press(BTN_FX);enc[ENC_SELECT]=1;panel_scan_knobs();
    assert(fx_picker && !gesture_active);
    press(BTN_GLO);fm1_ms+=HELP_HOLD_MS+1;release(BTN_FX);release(BTN_GLO);
    assert(!fx_picker && !fx_held && knob_bank==BANK_MIX && page==PAGE_HOME);
    press(BTN_FX);enc[ENC_KNOB1]=-3;panel_scan_knobs();assert(gesture_active);
    press(BTN_GLO);fm1_ms+=100;release(BTN_GLO);
    assert(!gesture_active && !fx_held && page==PAGE_GLO);
    release(BTN_FX);page=PAGE_HOME;glo_tapped=false;

    /* MIX: finer at low speed, capped acceleration, no coasting. */
    page=PAGE_HOME;knob_bank=BANK_MIX;selected_layer=0;
    panel_mix[active_city][0][MIX_PAN]=20;panel_publish();
    fm1_ms=10000;enc[ENC_KNOB2]=1;panel_scan_knobs();
    assert(panel_mix[active_city][0][MIX_PAN]==21);
    fm1_ms+=2000;panel_scan_knobs();assert(panel_mix[active_city][0][MIX_PAN]==21);
    fm1_ms+=60;enc[ENC_KNOB2]=-1;panel_scan_knobs();
    assert(panel_mix[active_city][0][MIX_PAN]==20);

    fm1_ms+=1000;panel_mix[active_city][0][MIX_PAN]=0;
    unsigned previous=0,largest=0,first=0;
    for(unsigned i=0;i<12;++i){
        fm1_ms+=5;enc[ENC_KNOB2]=1;panel_scan_knobs();
        const unsigned now=panel_mix[active_city][0][MIX_PAN],step=now-previous;
        previous=now;
        if(!i)first=step;
        if(step>largest)largest=step;
        assert(step<=10);
    }
    assert(first==1 && largest==10);
    fm1_ms+=3000;panel_scan_knobs();assert(panel_mix[active_city][0][MIX_PAN]==previous);

    /* No acceleration leaks across knobs, directions or banks. */
    assert(panel_knob_motion(0,1,false)==1);
    assert(panel_knob_motion(1,-1,false)==-1);
    fm1_ms+=300;
    for(unsigned bank=0;bank<=BANK_EQ;bank++){
        knob_bank=bank;panel_scan_knobs();
        for(unsigned k=0;k<4;++k){
            assert(panel_knob_motion(k,1,false)==1);
            for(unsigned i=0;i<15;++i){
                fm1_ms+=4;
                int step=panel_knob_motion(k,1,false);
                assert(step>=1 && step<=(bank==BANK_EQ?1:10));
            }
        }
    }
    knob_bank=BANK_MIX;
    page=PAGE_ADVANCED;advanced_row=ADV_CITY_TEMPO;advanced_detail=true;
    enc[ENC_KNOB3]=50;panel_scan_knobs();assert(city_swing[active_city]==40);
    enc[ENC_KNOB3]=-50;panel_scan_knobs();assert(!city_swing[active_city]);
    page=PAGE_HOME;advanced_detail=false;

    /* In SAVE, ALGORITHM changes the scope on the main row and selects the action on the POINT row. */
    page=PAGE_SAVE;save_row=save_kind=save_action=0;save_current_city=false;
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(save_current_city && !save_action);
    enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(!save_current_city);
    save_row=SAVE_POINT;save_kind=RETURN_POINT_KIND;point_available[RETURN_POINT_KIND]=point_present[RETURN_POINT_KIND]=true;enc[ENC_ALGORITHM]=1;panel_scan_knobs();assert(!save_current_city && save_action==1);
    save_row=save_kind=save_action=0;page=PAGE_HOME;

    /* Editing a held drum step turns it on if it was off. */
    page=PAGE_SEQ;seq_layer=0;
    {
        const unsigned slot=seq_current_slot(),lane=1;
        const GroovePattern *g=&groove_patterns[city_pattern_bank(layer_origin[active_city][0])][slot&3][slot>>2];
        unsigned step=0;
        while(step<16 && ((g->hit[lane]^drum_edit_mask(active_city,lane,slot))&(1u<<step)))++step;
        assert(step<16);
        held_seq_step=step;held_seq_lane=lane;held_seq_slot=slot;held_seq_city=active_city;
        held_seq_key=1;held_seq_at=fm1_ms-300u;
        enc[ENC_KNOB1]=2;panel_scan_knobs();
        assert((g->hit[lane]^drum_edit_mask(active_city,lane,slot))&(1u<<step));
        assert(shape_index(step_key(active_city,slot,lane,step))>=0);
        /* A second edit leaves the step on. */
        enc[ENC_KNOB1]=1;panel_scan_knobs();
        assert((g->hit[lane]^drum_edit_mask(active_city,lane,slot))&(1u<<step));
        panel_seq();
        held_seq_step=16;
    }

    /* MIXER calibration displays the audio load and resets the peak on entry. */
    page=PAGE_MIX;mix_calibration=true;mdma_audio_max_ticks=240u*900u;panel_dirty=true;panel_render();
    press(BTN_REC);assert(!mix_calibration);mdma_audio_max_ticks=5;press(BTN_SEL);enc[ENC_SELECT]=-1;panel_scan_knobs();press(BTN_OCT_UP);assert(mix_calibration && mdma_audio_max_ticks==0);mix_calibration=false;

    /* 256 stereo frames give 5802.67 us at 544 ticks per frame. */
    int32_t block[512]={0};
    simulated_ticks_per_read=4500u*FM1_TICKS_PER_US;
    groove_audio(block,256,false);
    assert(audio_lite && drum_stride==2);
    simulated_ticks_per_read=5000u*FM1_TICKS_PER_US;
    groove_audio(block,256,false);
    assert(audio_lite && drum_stride==4 && !compact_fx);
    /* Let the room fade out before the emergency FX tier. */
    for(unsigned i=0;i<10;++i){
        mix_delay_send=100;
        tail_frames=100;
        groove_audio(block,256,false);
    }
    assert(compact_fx);
    simulated_ticks_per_read=100u*FM1_TICKS_PER_US;
    for(unsigned i=0;i<1378u;++i)groove_audio(block,256,false);
    assert(audio_lite);
    groove_audio(block,256,false);
    assert(!audio_lite && drum_stride==1 && !compact_fx);

    /* Exercise both synth targets on the audio path at real sequencer steps. */
    active_city=0;panel_reset_city(0);qa_source=1;qa_running=1;
    groove_enabled=GROOVE_BASS|GROOVE_LEAD;
    uint32_t bass_reference[128],lead_reference[128];
    for(unsigned scene=0;scene<4;++scene){
        select_scene(0,scene);groove_publish();qa_ticks=0;++qa_start_serial;
        uint32_t first_bass=0;int last_lead=0;
        bool bass_changed=false,up=false,down=false;
        for(unsigned tick=1;tick<=128;++tick){
            qa_ticks=tick;memset(block,0,sizeof block);groove_audio(block,256,false);
            if(!scene){bass_reference[tick-1]=acid.goal_inc;lead_reference[tick-1]=lead_ghost.target_pitch;}
            else {assert(acid.goal_inc==bass_reference[tick-1]);assert((uint32_t)lead_ghost.target_pitch==lead_reference[tick-1]);}
            if(tick==1)first_bass=acid.goal_inc;
            bass_changed|=acid.goal_inc!=first_bass;
            if(last_lead){up|=lead_ghost.target_pitch>last_lead;down|=lead_ghost.target_pitch<last_lead;}
            last_lead=lead_ghost.target_pitch;
        }
        assert(bass_changed && up && down);
    }
    assert(melody_write(0,1,0,0,48) && melody_write(0,3,0,0,72));
    assert(melody_write(0,1,0,1,STEP_TIE) && melody_write(0,3,0,1,STEP_TIE));
    assert(melody_write(0,1,0,2,STEP_REST) && melody_write(0,3,0,2,STEP_REST));
    ++qa_start_serial;
    for(unsigned tick=1;tick<=3;++tick){
        qa_ticks=tick;memset(block,0,sizeof block);groove_audio(block,256,false);
        if(tick<3){assert(acid.goal_inc==groove_inc(24) && (uint32_t)lead_ghost.target_pitch==groove_inc(48));}
        assert(bass_step_rest==(tick==3) && lead_step_rest==(tick==3));
        assert((melody_midi_event[0]&127u)==(tick==3?0:48));
        assert((melody_midi_event[1]&127u)==(tick==3?0:72));
    }
    puts("BASS and LEAD match across 128 steps in four scenes, including MIDI notes, rests and sustain");
    /* All six drum lanes can be combined without writing a single pattern byte. */
    static const unsigned mute_keys[]={10,13,15,17,20,22};
    page=PAGE_SEQ;seq_layer=0;
    groove_encode(saved);
    for(unsigned mask=0;mask<64;mask++){
        for(unsigned lane=0;lane<6;lane++)if(drum_mutes&(1u<<lane))panel_key(mute_keys[lane]);
        assert(!drum_mutes);
        memset(drum_pool,0,sizeof drum_pool);drum_live=0;
        for(unsigned lane=0;lane<6;lane++){
            if(mask&(1u<<lane))panel_key(mute_keys[lane]);
            unsigned before=drum_live;
            drum_hit(lane,0,132,900);
            assert((drum_live==before)==!!(mask&(1u<<lane)));
        }
        assert(drum_mutes==mask);
        for(unsigned i=0;i<drum_live;i++)assert(!drum_muted(drum_pool[active_drums[i]].lane));
    }
    press(BTN_LFO);panel_key(17);release(BTN_LFO);assert(drum_mutes==55);
    panel_key(22);assert(drum_mutes==23);
    drum_hit(5,0,706,900);assert(drum_live);
    panel_key(22);drum_mute_tails();drum_sample_run(false);assert(!drum_live);
    const unsigned muted_lanes=drum_mutes;
    panel_set_layers(GROOVE_DRUMS);
    panel_key(25);assert(mdma_session_muted && drum_mutes==muted_lanes && !qa_ready_mask);
    panel_key(25);assert(!mdma_session_muted && drum_mutes==muted_lanes && qa_ready_mask==GROOVE_DRUMS);
    uint8_t after[GROOVE_RECORD];groove_encode(after);assert(!memcmp(saved,after,sizeof after));
    puts("64 drum mute combinations, solo, OP11 preserves lanes, delayed hit cancellation and unchanged save passed");
    /* Every page renders with the stubbed canvas. */
    for(page=PAGE_HOME;page<=PAGE_MIX;++page){panel_notice=0;panel_dirty=true;panel_render();}
    puts("panel: ARP, EDIT layer walk, solo/mute hold, knob feel, SAVE scope, SEQ step edit OK");
    page=PAGE_HOME;erases=0;qa_running=0;fm1_in.notes=0;
    memset(flash, 255, sizeof flash);
    /* Simulate occupied first copies of points 1, 3, 4. */
    for (unsigned k = 1; k <= 4; ++k)
        if (k != 2) flash[k*8192] = 0x42;
    save_probe_boot();
    assert(point_available[2]);
    press(BTN_SAVE);
    enc[ENC_SELECT]=1;panel_scan_knobs();
    assert(save_row==SAVE_POINT && save_kind==2 && !point_present[2]);
    press(BTN_OCT_UP);assert(save_confirm);press(BTN_OCT_DOWN);
    enc[ENC_ALGORITHM]=-1;panel_scan_knobs();
    assert(save_row==SAVE_POINT && save_kind==2 && save_action==0);
    enc[ENC_SELECT]=1;panel_scan_knobs();
    assert(save_row==SAVE_MAIN && !save_kind && !save_confirm);
    assert(erases == 0);
    /* Keep a valid point readable when its other sector is occupied. */
    save_kind = 2;
    save_action = 0;
    groove_sounding = groove_enabled = 0;
    groove_publish();
    save_probe_poll(true);
    for (unsigned i = 0; i < 100 && mdma_store_pending(&groove_store); ++i)
        save_probe_poll(false);
    assert(point_present[2] && !mdma_store_pending(&groove_store));
    flash[2*8192 + 4096] = 0x42;
    save_probe_boot();
    assert(point_present[2] && !point_available[2]);
    save_row = SAVE_MAIN;
    enc[ENC_SELECT] = 1;
    panel_scan_knobs();
    assert(save_kind == 2 && save_action == 1);
    unsigned previous_erases = erases;
    save_probe_poll(true);
    assert(!strcmp(panel_notice, "BACKUP LOADED") && erases == previous_erases);

    /* A pending change must never retarget a confirmed destructive action. */
    for(unsigned tab=0;tab<=LAB_SYSTEM;tab++)assert(panel_text_length(lab_names[tab])<=8);
    for(unsigned i=0;i<2;i++){
        page=i?PAGE_SAVE:PAGE_GLO;
        groove_enabled=GROOVE_DRUMS;
        panel_turn_city(1);
        const unsigned next=queued_city;
        const unsigned source=active_city;
        assert(next<CITY_COUNT && next!=source);
        groove_edits[source].bpm=108;
        groove_edits[next].bpm=144;
        if(i)save_confirm=true;
        else global_confirmation=GLO_RESET+1;
        ++city_switch_serial;
        panel_city_poll();
        assert(active_city==next && queued_city==CITY_COUNT);
        assert(groove_edits[source].bpm==108 && groove_edits[next].bpm==144);
        assert((groove_command&255u)==144);
        assert(!save_confirm && !global_confirmation);
        panel_turn_city(1);
        enc[ENC_PRESETS]=-1;
        panel_scan_knobs();
        assert(queued_city==CITY_COUNT && active_city!=next);
        assert(erases==previous_erases);
    }
    puts("Queued cities leave no stale reviews or pending destination after immediate selection");
    test_pattern_transfer();
    test_city_downbeat_tempo();
}
