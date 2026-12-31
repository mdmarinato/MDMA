/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define MDMA_ACCESS_TEST 1
#define MDMA_VISUAL_MIDI_LAB 1
#define MDMA_CREATIVE_UI_TEST 1
#define APP_VER "test"
static bool access_send(const uint8_t *,unsigned);
#define main panel_suite
#include "test-panel.c"
#undef main

static uint16_t remote[240*240];
static char spoken[1024];
static unsigned speech,rectangles,frames,info,answers;
static bool blocked;
static uint8_t map_packet[120];
static unsigned map_packets,map_bytes;
static uint8_t visual_packet[VISUAL_PACKET_SIZE];
static unsigned visual_packets;
static unsigned pair(const uint8_t *p){return p[0]+128*p[1];}
static bool access_send(const uint8_t *p,unsigned n)
{
    if(blocked)return false;
    assert(n>=6 && n<=156 && p[0]==240 && p[1]==125 && p[n-1]==247);
    for(unsigned i=1;i<n-1;i++)assert(p[i]<128);
    if(p[2]=='S' && p[3]=='R'){
        if(p[4]==1){assert(p[5]==1 && !strcmp((const char *)p+6,"MDMA test"));answers++;}
        else{
            assert(p[4]==16 && n>7);
            if(p[5])spoken[0]=0;
            assert(strlen(spoken)+n<sizeof spoken);
            strncat(spoken,(const char *)p+6,n-7);
            speech++;
        }
        return true;
    }
    if(p[2]=='M' && p[3]=='P'){
        assert(n<=sizeof map_packet);
        memcpy(map_packet,p,n);map_packets++;map_bytes=n;
        return true;
    }
    if(p[2]=='V' && p[3]=='S'){
        assert(n==sizeof visual_packet);
        memcpy(visual_packet,p,n);visual_packets++;
        return true;
    }
    assert(p[2]=='B' && p[3]=='S');
    if(p[4]==1){
        assert(p[5]==2 && pair(p+6)==240 && pair(p+8)==240 && p[10]==0);
        info++;
    }else if(p[4]==3)frames++;
    else{
        assert(p[4]==2);
        unsigned x=pair(p+5),y=pair(p+7),w=pair(p+9),h=pair(p+11),at=0;
        assert(w && h && x+w<=240 && y+h<=240);
        uint16_t colors[64]={0},last=0;
        for(unsigned i=13;i<n-1;){
            unsigned b=p[i++],count=1;
            if(b<64)last=colors[b];
            else if(b<96)count=b-63;
            else if(b<112){assert(i<n-1);count=33+(b-96)*128+p[i++];}
            else{
                assert(b<116 && i+1<n-1);
                last=(b-112)*16384+p[i]*128+p[i+1];i+=2;
                colors[((last>>11)*3+((last>>5)&63)*5+(last&31)*7)%64]=last;
            }
            assert(at+count<=w*h);
            while(count--){remote[(y+at/w)*240+x+at%w]=last;at++;}
        }
        assert(at==w*h);rectangles++;
    }
    return true;
}
static void drain(void)
{
    for(unsigned i=0;i<3000;i++){
        access_poll(true);
        if(!reader.pending && !reader.answer && !mirror.info && !mirror.blank &&
           mirror.read==mirror.write && !mirror.changed)return;
    }
    assert(!"accessibility queue stalled");
}
static void draw(void)
{
    fm1_ms+=125;
    access_poll(true);
    panel_show();panel_render();
    fm1_ms+=125;drain();
}
static void capture_map(void)
{
    const uint8_t start[]={0x7d,'M','P',0,17},keep[]={0x7d,'M','P',4,17},stop[]={0x7d,'M','P',3,17};
    page=PAGE_STAGE;advanced_detail=false;active_city=0;playing_city=2;live_scene=1;
    fm1_ms=1000;mdma_audio_frame=0xfffffff0u;
    assert(access_request(start,sizeof start));
    blocked=true;access_poll(true);assert(!map_packets);
    fm1_ms+=50;blocked=false;access_poll(true);
    assert(map_packets==1 && map_bytes==104 && map_packet[4]==1 && map_packet[5]==17);
    assert(map_packet[6]==112 && map_packet[10]==15);
    assert(map_packet[11]==0 && map_packet[12]==2 && map_packet[13]==1);
    assert(map_packet[19]==63 && map_packet[20]==1); /* Vocal present; empty Sample absent. */
    fm1_ms+=50;access_poll(true);assert(map_packets==1);
    panel_mix[0][0][MIX_PAN]=33;
    fm1_ms+=50;mdma_audio_frame=12;
    access_poll(true);
    assert(map_packets==2 && map_packet[4]==2 && map_packet[6]==12 && map_packet[10]==0);
    unsigned matched=0;
    for(unsigned i=11;i<map_bytes-1;i+=2)matched|=map_packet[i]==12 && map_packet[i+1]==33;
    assert(matched);
    page=PAGE_ADVANCED;advanced_row=ADV_WIFI;advanced_detail=true;
    fm1_ms+=50;access_poll(true);assert(map_packets==2);
    assert(access_request(keep,sizeof keep));
    page=PAGE_STAGE;advanced_detail=false;fm1_ms+=50;access_poll(true);
    assert(map_packets==3 && map_packet[4]==1);
    assert(access_request(stop,sizeof stop));
    fm1_ms+=50;access_poll(true);assert(!map_capture.active && map_packets==3);
    assert(access_request(start,sizeof start));fm1_ms+=MAP_LEASE;access_poll(true);
    assert(!map_capture.active && map_packets==3);
    page=PAGE_HOME;active_city=playing_city=live_scene=0;
}


static void visual_capture(void)
{
    const uint8_t start[]={0x7d,'V','S',0,1,42},keep[]={0x7d,'V','S',4,1,42},
        stop[]={0x7d,'V','S',3,1,42},wrong[]={0x7d,'V','S',3,1,43},
        bad[]={0x7d,'V','S',0,2,42};
    fm1_ms=0xfffffff0u;page=PAGE_HOME;active_city=0;playing_city=2;
    groove_enabled=1;live_scene=3;groove_edits[2].bpm=140;
    panel_meter_active=true;panel_pcm_peaks[0]=16384;
    panel_drum_position=12;mdma_audio_frame=0xfffffff0u;
    access_poll(true);assert(!visual_packets);
    assert(access_request(bad,sizeof bad));access_poll(true);assert(!visual_packets);
    assert(access_request(start,sizeof start));access_poll(true);
    const uint8_t expected[]={0xf0,0x7d,'V','S',1,1,42,112,127,127,127,15,2,3,12,1,7,12,63,0xf7};
    assert(visual_packets==1 && !memcmp(visual_packet,expected,sizeof expected));
    assert(access_request(start,sizeof start));access_poll(true);assert(visual_packets==1);
    assert(access_request(wrong,sizeof wrong));
    fm1_ms+=49;access_poll(true);assert(visual_packets==1);
    fm1_ms++;blocked=true;access_poll(true);assert(visual_packets==1);
    blocked=false;access_poll(true);assert(visual_packets==1);
    fm1_ms+=50;panel_meter_active=false;mdma_audio_frame=12;access_poll(true);
    assert(visual_packets==2 && visual_packet[7]==12 && visual_packet[11]==0);
    assert(visual_packet[16]==3 && visual_packet[18]==0);
    page=PAGE_ADVANCED;advanced_row=ADV_WIFI;advanced_detail=true;
    fm1_ms+=50;access_poll(true);assert(visual_packets==2);
    assert(access_request(keep,sizeof keep));
    page=PAGE_HOME;advanced_detail=false;groove_enabled=0;
    fm1_ms+=50;access_poll(true);assert(visual_packets==3);
    assert(visual_packet[12]==0 && visual_packet[16]==0 && visual_packet[17]==0);
    assert(access_request(stop,sizeof stop));fm1_ms+=50;
    access_poll(true);assert(visual_packets==3);
    assert(access_request(start,sizeof start));access_poll(false);assert(!visual_signal.active);
    assert(access_request(start,sizeof start));fm1_ms+=VISUAL_LEASE;
    assert(access_request(keep,sizeof keep));access_poll(true);
    assert(!visual_signal.active && visual_packets==3);
    /* Subscription churn cannot raise the 20 Hz cap. A newly selected
     * token receives the next fresh event, never a replay/backlog. */
    assert(access_request(start,sizeof start));access_poll(true);
    assert(visual_packets==4);
    const uint8_t new_token[]={0x7d,'V','S',0,1,43};
    for(unsigned i=0;i<49;i++){
        assert(access_request(stop,sizeof stop));
        assert(access_request(start,sizeof start));
        fm1_ms++;access_poll(true);
    }
    assert(visual_packets==4);
    assert(access_request(new_token,sizeof new_token));
    fm1_ms++;access_poll(true);
    assert(visual_packets==5 && visual_packet[6]==43);

    /* The effective clock owner determines running and BPM. An external
     * source selected but stopped must not announce stale local solo. */
    qa_source=3;qa_running=0;sample_pattern.solo=true;groove_enabled=1;
    groove_edits[0].scene=2;groove_edits[0].bpm=128;
    panel_meter_active=true;panel_pcm_peaks[0]=0xffffffffu;
    fm1_ms+=50;access_poll(true);
    assert(visual_packets==6 && visual_packet[12]==0 && visual_packet[13]==2);
    assert(visual_packet[14]==0 && visual_packet[15]==1 && visual_packet[16]==0 && visual_packet[18]==0);

    /* BLE, USB and TRS external clock sources share the same authority. */
    for(unsigned source=1;source<=3;source++){
        qa_source=source;qa_running=1;qa_external_bpm=175;playing_city=2;
#if MDMA_BLE_INTEROP_LAB
        qa_measured_bpm=175;qa_clock_seen=true;qa_last_clock=fm1_ms;
#endif
        live_scene=1;panel_drum_position=15;panel_pcm_peaks[0]=16384;
        panel_pcm_peaks[LAYER_COUNT-1]=0xffffffffu;
        fm1_ms+=50;access_poll(true);
        assert(visual_packets==6+source && visual_packet[12]==2 && visual_packet[13]==1);
        assert(visual_packet[14]==47 && visual_packet[15]==1 && visual_packet[16]==7);
        assert(visual_packet[17]==15 && visual_packet[18]==127);
    }
    /* Internal active-city BPM reflects the published render command, not
     * the edited future value. Scene and step follow the playing state. */
    qa_source=qa_running=0;playing_city=active_city=0;live_scene=3;
    groove_command=(groove_command&~255u)|137u;groove_edits[0].bpm=182;
    panel_drum_position=0;panel_pcm_peaks[LAYER_COUNT-1]=0;panel_pcm_peaks[0]=32767;
    fm1_ms+=50;access_poll(true);
    assert(visual_packets==10 && visual_packet[12]==0 && visual_packet[13]==3);
    assert(visual_packet[14]==9 && visual_packet[15]==1 && visual_packet[17]==0 && visual_packet[18]==126);
    panel_drum_position=~0u;panel_pcm_peaks[0]=32768;
    fm1_ms+=50;access_poll(true);
    assert(visual_packets==11 && visual_packet[16]==5 && visual_packet[17]==0 && visual_packet[18]==127);
    page=PAGE_ADVANCED;advanced_detail=true;
    const unsigned private_rows[]={ADV_WIFI,ADV_RADIO,ADV_BT};
    for(unsigned i=0;i<sizeof private_rows/sizeof *private_rows;i++){
        advanced_row=private_rows[i];fm1_ms+=50;access_poll(true);
        assert(visual_packets==11);
    }
    page=PAGE_HOME;advanced_detail=false;sample_pattern.solo=false;groove_enabled=0;
    fm1_ms+=50;access_poll(true);
    assert(visual_packets==12 && visual_packet[13]==2 && visual_packet[16]==0);
    const uint8_t new_stop[]={0x7d,'V','S',3,1,43};
    assert(access_request(new_stop,sizeof new_stop));
    active_city=playing_city=live_scene=0;panel_drum_position=~0u;
    panel_pcm_peaks[0]=0;panel_meter_active=false;
}

static void sample_capture_feedback(void)
{
    const uint8_t hello[]={125,'S','R',1,1},where[]={125,'S','R',3};
    const unsigned views[]={PAGE_HOME,PAGE_STAGE,PAGE_MIX};
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_defaults();
        panel_skin=skin;
        advanced_detail=false;
        page=PAGE_HOME;
        sample_focus=true;vocal_focus=false;mix_calibration=false;
        knob_bank=BANK_MIX;
        access_request(hello,sizeof hello);
        press(BTN_FX);enc[ENC_SELECT]=BANK_SOUND-BANK_MIX;panel_scan_knobs();release(BTN_FX);
        assert(knob_bank==BANK_SOUND);
        creative_set(CREATIVE_MIX,100);
        enc[ENC_KNOB1]=-20;panel_scan_knobs();
        assert(creative_get(CREATIVE_MIX)==80);
        press(BTN_GLO);fm1_ms+=HELP_HOLD_MS+1;
        access_request(where,sizeof where);draw();
        assert(strstr(spoken,"LEVEL TONE LOW EQ HIGH EQ"));
        release(BTN_GLO);
        creative_deck_set(101);
        creative_mock_state=CREATIVE_CAPTURE;
        for(unsigned i=0;i<3;i++){
            page=views[i];stage_enabled=page==PAGE_STAGE;
            sample_focus=true;advanced_detail=false;
            access_request(where,sizeof where);draw();
            assert(strstr(spoken,"Recording") && !strstr(spoken,"Empty"));
            creative_mock_waiting=true;
            access_request(where,sizeof where);draw();
            assert(strstr(spoken,"Waiting for downbeat") && !strstr(spoken,"Empty"));
            creative_mock_waiting=false;
            assert(strstr(spoken,"Deck") && strstr(spoken,"100"));
            press(BTN_EDIT);press(BTN_FX);release(BTN_FX);release(BTN_EDIT);
            assert(sample_editor() && sample_bank==SAMPLE_CAPTURE);
            assert(creative_state()==CREATIVE_CAPTURE && creative_deck()==101);
        }
        creative_mock_state=CREATIVE_LIVE;
        creative_deck_set(0);
        press(BTN_HOME);assert(sample_list());
        press(BTN_ENV);release(BTN_ENV);
        access_request(where,sizeof where);draw();
        assert(strstr(spoken,"ENV") && strstr(spoken,"ATTACK") && strstr(spoken,"RELEASE"));
        press(BTN_LFO);release(BTN_LFO);
        enc[ENC_KNOB3]=127;panel_scan_knobs();
        access_request(where,sizeof where);draw();
        assert(strstr(spoken,"LFO") && strstr(spoken,"DEPTH 127") && strstr(spoken,"PHASE"));
        enc[ENC_KNOB3]=-127;panel_scan_knobs();
        for(unsigned i=0;i<4;i++){
            access_request(hello,sizeof hello);
            char slot[]="LFO A";slot[4]+=i;
            access_request(where,sizeof where);draw();
            assert(strstr(spoken,slot));
            enc[ENC_ALGORITHM]=1;panel_scan_knobs();
        }
        sample_focus=false;vocal_focus=true;
        enc[ENC_KNOB3]=37;panel_scan_knobs();
        access_request(where,sizeof where);draw();
        assert(strstr(spoken,"Vocal") && strstr(spoken,"DEPTH 37"));
        enc[ENC_KNOB3]=-37;panel_scan_knobs();
        for(unsigned i=0;i<4;i++){
            access_request(hello,sizeof hello);
            char slot[]="LFO A";slot[4]+=i;
            access_request(where,sizeof where);draw();
            assert(strstr(spoken,slot));
            enc[ENC_ALGORITHM]=1;panel_scan_knobs();
        }
    }
}

static void empty_sample_shortcuts(void)
{
    const uint8_t hello[]={125,'S','R',1,1},where[]={125,'S','R',3};
    const unsigned views[]={PAGE_HOME,PAGE_STAGE,PAGE_MIX};
    const unsigned keys[]={BTN_SEL,BTN_REC,BTN_EDIT};
    for(unsigned skin=0;skin<SKIN_COUNT;skin++)
        for(unsigned i=0;i<3;i++)
            for(unsigned k=0;k<3;k++){
                panel_defaults();
                panel_skin=skin;
                page=views[i];stage_enabled=page==PAGE_STAGE;
                sample_focus=true;vocal_focus=false;mix_calibration=false;
                knob_bank=BANK_MIX;map_static=false;
                assert(sample_list() && !creative_ready());
                access_request(hello,sizeof hello);access_request(where,sizeof where);draw();
                assert(strstr(spoken,"Empty"));
                if(i)assert(!strstr(spoken,"Record opens Capture"));
                unsigned key=keys[k];
                bool rec=key==BTN_REC;
                press(key);release(key);
                if(!i && rec){
                    assert(strstr(spoken,"Record opens Capture"));
                    assert(sample_editor() && sample_bank==SAMPLE_CAPTURE);
                    access_request(where,sizeof where);draw();
                    assert(strstr(spoken,"Selected CHOP") && strstr(spoken,"K3 INPUT RADIO") &&
                           strstr(spoken,"K4 BT FADE OFF"));
                    enc[ENC_KNOB3]=1;panel_scan_knobs();draw();
                    assert(!strcmp(spoken,"K3 INPUT BLUETOOTH"));
                    enc[ENC_KNOB4]=51;panel_scan_knobs();draw();
                    assert(!strcmp(spoken,"K4 BT FADE LOCAL 50 BT 50"));
                    creative_input_set(0);creative_deck_set(0);
                }else if(key==BTN_EDIT){
                    assert(sample_editor() && sample_bank==SAMPLE_CAPTURE);
                }else if(i==0){
                    assert(strstr(spoken,"Sel opens Radio"));
                    assert(page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_RADIO);
                }else if(i==1){
                    assert(strstr(spoken,rec?"record opens Scope":"Sel toggles static"));
                    if(rec)assert(page==PAGE_LAB && lab_tab==LAB_SCOPE);
                    else assert(page==PAGE_STAGE && map_static);
                }else{
                    assert(strstr(spoken,rec?"record opens Store":"Sel opens Mix"));
                    assert(page==PAGE_MIX_TOOLS && mix_tool==(rec?MIX_STORE_A:MIX_LEVELS));
                }
            }
}

static void tempo_knob_feedback(void)
{
    const uint8_t hello[]={125,'S','R',1,1},where[]={125,'S','R',3};
    const char *const expected[]={"BPM RELEASE MANUAL","CITY BPM 121","SWING % 6"};
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_defaults();
        panel_skin=skin;
        page=PAGE_ADVANCED;advanced_fx_menu=advanced_detail=true;
        advanced_row=ADV_CITY_TEMPO;
        tempo_manual[active_city]=0;
        groove_edits[active_city].bpm=120;
        city_swing[active_city]=5;
        assert(access_request(hello,sizeof hello));
        assert(access_request(where,sizeof where));
        draw();
        for(unsigned k=0;k<3;k++){
            enc[ENC_KNOB1+k]=1;
            panel_scan_knobs();
            draw();
            if(strcmp(spoken,expected[k]))fprintf(stderr,"Tempo skin %u knob %u: %s\n",skin,k+1,spoken);
            assert(!strcmp(spoken,expected[k]));
        }
        unsigned said=speech;
        enc[ENC_KNOB4]=1;
        panel_scan_knobs();
        draw();
        assert(speech==said);
        assert(access_request(where,sizeof where));
        draw();
        for(unsigned k=0;k<3;k++)assert(strstr(spoken,expected[k]));
    }
}

static void save_session_warning(void)
{
    const uint8_t hello[]={125,'S','R',1,1},where[]={125,'S','R',3};
    assert(access_request(hello,sizeof hello));
    memset(flash,255,sizeof flash);
    save_probe_boot();groove_autosave_boot();
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;
        page=PAGE_HOME;sample_focus=true;vocal_focus=false;
        creative_mock_ready=true;creative_mock_state=CREATIVE_LOOP;
        press(BTN_SAVE);release(BTN_SAVE);
        press(BTN_OCT_UP);release(BTN_OCT_UP);
        assert(save_confirm);
        assert(access_request(where,sizeof where));draw();
        assert(strstr(spoken,"SAVE ALL CITIES?") && strstr(spoken,"SAMPLE / VOCAL NOT SAVED"));
        press(BTN_OCT_DOWN);release(BTN_OCT_DOWN);
        assert(!save_confirm && creative_ready());
        press(BTN_GLO);fm1_ms+=HELP_HOLD_MS+1;
        assert(access_request(where,sizeof where));draw();
        assert(strstr(spoken,"SAMPLE / VOCAL NOT SAVED"));
        release(BTN_GLO);
    }
    creative_mock_ready=false;creative_mock_state=CREATIVE_LIVE;
    page=PAGE_HOME;sample_focus=false;
}

static void backup_transport_warning(void)
{
    const uint8_t where[]={125,'S','R',3},hello[]={125,'S','R',1,1};
    memset(flash,255,sizeof flash);
    save_probe_boot();groove_autosave_boot();
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;page=PAGE_HOME;groove_enabled=GROOVE_ALL;
        assert(access_request(hello,sizeof hello));
        const unsigned before=erases;
        press(BTN_SAVE);release(BTN_SAVE);
        enc[ENC_SELECT]=1;panel_scan_knobs();
        assert(save_row==SAVE_POINT);
        press(BTN_OCT_UP);release(BTN_OCT_UP);
        assert(save_confirm);
        assert(access_request(where,sizeof where));draw();
        assert(strstr(spoken,"CREATE BACKUP?") && strstr(spoken,"PLAYBACK WILL STOP"));
        press(BTN_OCT_DOWN);release(BTN_OCT_DOWN);
        assert(!save_confirm && groove_enabled==GROOVE_ALL && erases==before);
        groove_enabled=0;
        press(BTN_OCT_UP);release(BTN_OCT_UP);
        assert(access_request(where,sizeof where));draw();
        assert(strstr(spoken,"CREATE BACKUP?") && !strstr(spoken,"PLAYBACK WILL STOP"));
        press(BTN_OCT_DOWN);release(BTN_OCT_DOWN);
    }
    page=PAGE_HOME;
}

/* CITY BACKUP excludes session material just as MAIN SAVE does. */
static void backup_session_warning(void)
{
    const uint8_t where[]={125,'S','R',3},hello[]={125,'S','R',1,1};
    unsigned mismatches=0;
    memset(flash,255,sizeof flash);
    save_probe_boot();groove_autosave_boot();
    const char *const questions[]={"CREATE BACKUP?","REPLACE BACKUP?","LOAD BACKUP?","DELETE BACKUP?"};
    for(unsigned skin=0;skin<SKIN_COUNT;skin++)
        for(unsigned scenario=0;scenario<4;scenario++){
            const char *question=questions[scenario];
            panel_skin=skin;page=PAGE_HOME;groove_enabled=GROOVE_ALL;
            creative_mock_ready=true;creative_mock_state=CREATIVE_LOOP;
            point_present[RETURN_POINT_KIND]=scenario!=0;
            assert(access_request(hello,sizeof hello));
            const unsigned before=erases;
            press(BTN_SAVE);release(BTN_SAVE);
            enc[ENC_SELECT]=1;panel_scan_knobs();
            if(scenario>1){
                enc[ENC_ALGORITHM]=(int)scenario-1;
                panel_scan_knobs();
            }
            assert(save_row==SAVE_POINT && save_kind && save_action==(scenario>1?scenario-1:0));
            press(BTN_OCT_UP);release(BTN_OCT_UP);assert(save_confirm);
            assert(access_request(where,sizeof where));draw();
            assert(strstr(spoken,question) && strstr(spoken,"PLAYBACK WILL STOP"));
            const bool disclosed=strstr(spoken,"SAMPLE / VOCAL NOT SAVED")!=NULL;
            if(disclosed!=(scenario<=1)){
                fprintf(stderr,"Incorrect session warning: skin %u, %s\n",skin,question);
                mismatches++;
            }
            press(BTN_OCT_DOWN);release(BTN_OCT_DOWN);
            assert(!save_confirm && groove_enabled==GROOVE_ALL && creative_ready() && erases==before);
        }
    creative_mock_ready=false;creative_mock_state=CREATIVE_LIVE;
    point_present[RETURN_POINT_KIND]=false;
    page=PAGE_HOME;
    assert(mismatches==0);
}

#ifndef MDMA_ACCESS_EMBED
int main(void)
{
    capture_map();
    visual_capture();
    panel_defaults();groove_publish();
    const uint8_t hello[]={125,'S','R',1,1},where[]={125,'S','R',3},bye[]={125,'S','R',2};
    const uint8_t view[]={125,'B','S',0,2,3},backup[]={125,'M','D','M','A',1};
    assert(!access_request(backup,sizeof backup));
    draw();assert(!rectangles && !speech && !answers);
    assert(access_request(hello,sizeof hello));draw();
    assert(answers==1 && strstr(spoken,"List") && strstr(spoken,"VOLUME"));
    unsigned said=speech;
    draw();assert(speech==said);
    access_request(where,sizeof where);draw();assert(speech>said);
    vocal_focus=true;
    knob_bank=BANK_FX;access_request(where,sizeof where);draw();
    assert(strstr(spoken,"REVERB") && !strstr(spoken,"PITCH"));
    knob_bank=BANK_EQ;access_request(where,sizeof where);draw();
    assert(strstr(spoken,"LOW MID") && !strstr(spoken,"PITCH"));
    knob_bank=BANK_MIX;access_request(where,sizeof where);draw();
    assert(strstr(spoken,"VOLUME") && !strstr(spoken,"PITCH"));
    knob_bank=BANK_SOUND;access_request(where,sizeof where);draw();
    assert(strstr(spoken,"PITCH") && !strstr(spoken,"REVERB"));
    knob_bank=BANK_MIX;
    vocal_focus=false;
    page=PAGE_GLO;
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;
        access_request(hello,sizeof hello);
        global_row=GLO_CLOCK;draw();
        assert(strstr(spoken,"CLOCK") && !strstr(spoken,"SOUND"));
        const char *help_tip=strstr(spoken,"HOLD GLO FOR HELP");
        assert(strstr(spoken,"SELECT ROW ALGORITHM VALUE") && help_tip);
        assert(!strstr(help_tip+1,"HOLD GLO FOR HELP"));
        unsigned global_said=speech;draw();assert(speech==global_said);
        display_error=true;draw();
        assert(strstr(spoken,"STORAGE ERROR") && !strstr(spoken,"HOLD GLO FOR HELP"));
        display_error=false;
        global_row=GLO_SYSTEM;draw();
        assert(strstr(spoken,"Octave plus OPEN SYSTEM") && !strstr(spoken,"CITIES"));
        global_row=GLO_MIDI;draw();
        assert(!strstr(spoken,"Octave plus Octave plus"));
        global_row=GLO_ADVANCED;draw();
        assert(!strcmp(spoken,"GLOBAL City Buzios ADVANCED Octave plus OPEN ADVANCED"));
        global_confirmation=GLO_RESET+1;draw();
        assert(strstr(spoken,"RESET") && strstr(spoken,"Octave plus CONFIRM"));
        global_confirmation=0;
    }
    page=PAGE_ADVANCED;advanced_row=ADV_MIXER;advanced_detail=true;draw();
    assert(strstr(spoken,"MIXER") && strstr(spoken,"FILTER"));
    enc[ENC_KNOB1]=-10;panel_scan_knobs();said=speech;
    fm1_ms+=120;panel_show();panel_render();access_poll(true);
    assert(speech==said);fm1_ms+=120;drain();assert(speech>said);
    assert(strstr(spoken,"VOLUME") && !strstr(spoken,"FILTER"));
    access_request(where,sizeof where);draw();
    assert(strstr(spoken,"VOLUME") && strstr(spoken,"FILTER"));
    glo_held=true;glo_at=fm1_ms-1000;draw();
    assert(strstr(spoken,"Help") && strstr(spoken,"CHANGE CITY"));
    glo_held=false;
    access_request(view,sizeof view);drain();assert(info==1);
    for(unsigned i=0;i<240*240;i++)cv_px[i]=i%12?0x1234:0x5678;
    mirror_region(0,0,240,240,cv_px);
    blocked=true;access_poll(true);assert(!mirror.read);
    blocked=false;drain();assert(frames && rectangles);
    for(unsigned i=0;i<240*240;i++)assert(remote[i]==(i%12?0x3412:0x7856));
    unsigned before=rectangles;
    mirror_region(0,0,240,240,cv_px);drain();
    assert(before==rectangles);
    cv_px[1]=0x2211;
    mirror_region(0,0,240,240,cv_px);drain();
    assert(rectangles==before+1 && remote[1]==0x1122);
    for(unsigned i=0;i<240*240;i++)cv_px[i]=(uint16_t)(i*46337u);
    /* Deliberately overflow the staging buffer and complete successive redraws. */
    for(unsigned pass=0;pass<20;pass++){
        for(unsigned y=0;y<240;y+=80)mirror_region(0,y,240,80,cv_px+240*y);
        drain();
        if(!mirror.redraw)break;
    }
    assert(!mirror.redraw);
    for(unsigned i=0;i<240*240;i++)assert(remote[i]==(uint16_t)(cv_px[i]<<8|cv_px[i]>>8));
    access_request(hello,sizeof hello);access_request(view,sizeof view);
    advanced_row=ADV_WIFI;net.screen=NET_PASS;strcpy(net.ssid,"PRIVATE NAME");
    strcpy(net.input,"privatepass");net.len=11;draw();
    assert(strstr(spoken,"Private password") && !strstr(spoken,"PRIVATE NAME") && !strstr(spoken,"privatepass"));
    for(unsigned i=0;i<240*240;i++)assert(!remote[i]);
    net.ip=0xC0000201u;net.screen=NET_LIST;net.state=NET_CONNECTED;net.row=NET_WEB_ROW;draw();
    assert(strstr(spoken,"Open Radio") && !strstr(spoken,"192.0.2.1"));
    before=rectangles;advanced_row=ADV_RADIO;draw();
    assert(rectangles==before && strstr(spoken,"Radio"));
    advanced_row=ADV_BT;bt_role=BT_MIDI;draw();
#if MDMA_BLE_INTEROP_LAB
    assert(rectangles==before && strstr(spoken,"BLE MIDI in and out"));
#else
    assert(rectangles==before && strstr(spoken,"BLE MIDI input"));
#endif
    bt_role=BT_HEADPHONES;draw();
    assert(rectangles==before && strstr(spoken,"Headphones"));
    bt_role=BT_RECEIVE;
    advanced_detail=false;draw();assert(rectangles>before);
    for(unsigned skin=0;skin<SKIN_COUNT;skin++){
        panel_skin=skin;
        for(page=PAGE_HOME;page<=PAGE_ADVANCED;page++){
            access_request(hello,sizeof hello);
            access_request(where,sizeof where);
            draw();assert(spoken[0]);
            if(page==PAGE_SEQ)assert(strstr(spoken,"Sequencer"));
            if(page==PAGE_ADVANCED)assert(strstr(spoken,"ADVANCED"));
            if(page==PAGE_LAB){
                for(lab_tab=0;lab_tab<=LAB_SYSTEM;lab_tab++){
                    access_request(hello,sizeof hello);access_request(where,sizeof where);
                    draw();assert(spoken[0]);
                    if(lab_tab==LAB_ENV)assert(strstr(spoken,"ENVELOPE"));
                }
                lab_tab=0;
            }
        }
    }
    access_request(bye,sizeof bye);assert(!reader.active);
    fm1_ms=UINT32_MAX-1;access_request(hello,sizeof hello);access_request(view,sizeof view);
    fm1_ms+=3001;access_poll(true);assert(!mirror.active && reader.active);
    fm1_ms+=2000;access_poll(true);assert(!reader.active);
    access_request(hello,sizeof hello);access_request(view,sizeof view);
    access_poll(false);assert(!reader.active && !mirror.active);
    empty_sample_shortcuts();
    sample_capture_feedback();
    tempo_knob_feedback();
    save_session_warning();
    backup_transport_warning();
    backup_session_warning();
    puts("Reader v1, Big Screen v2, backpressure, pixel recovery, privacy and expiry passed");
}
#endif
