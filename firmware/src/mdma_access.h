/* SPDX-License-Identifier: GPL-3.0-only */
/* USB-MIDI accessibility. Connected applications request data with HELLO.
 * Never call from the audio or USB interrupt. Reserve whole SysEx events
 * before sending, leaving space for control traffic and pending notes. */
#pragma once
#if defined(MDMA_TARGET) || defined(MDMA_ACCESS_TEST)
#ifndef MDMA_ACCESS_TEST
static bool access_send(const uint8_t *p,unsigned n)
{
    if(!usb.config || sx_busy || sx_open || mo_w!=mo_r ||
       so_w-so_r+(n+2)/3+4>SXQ)return false;
    return ota_wire_send(p,n)==0;
}
#endif
#include "mdma_mirror.h"
#include "mdma_map_capture.h"

#ifdef MDMA_VISUAL_MIDI_LAB
#include "mdma_visual_signal.h"
static VisualSignal visual_signal;

static bool visual_send(bool connected,bool hidden)
{
    if(!visual_due(&visual_signal,fm1_ms,connected,hidden))return false;
#ifdef MDMA_TARGET
    /* Do not build up stale snapshots behind a stalled USB host or other
     * SysEx producer. Standard USB messages retain the existing priority. */
    if(so_w!=so_r)return false;
#endif
    VisualSnapshot v={0};
#ifdef MDMA_TARGET
    uint32_t mask=plat_lock();
#endif
    v.frame=mdma_audio_frame;
    /* Use the same external-clock authority and published internal tempo
     * as the renderer (including the opt-in BLE clock leader/follower). */
    v.running=qa_source?qa_running:(groove_enabled || sample_pattern.solo);
    v.city=v.running?playing_city:active_city;
    v.scene=v.running?live_scene:groove_edits[active_city].scene;
    v.bpm=qa_source && qa_running?qa_tempo():
        v.running && v.city==active_city?groove_command&255u:
        groove_edits[v.city<CITY_COUNT?v.city:active_city].bpm;
    if(v.city>=CITY_COUNT)v.city=127;
    v.step_valid=panel_drum_position!=~0u;
    v.step=panel_drum_position&15u;
    /* Observe meters already computed for the hardware display. Do not
     * turn on extra metering or add any per-sample processing. */
    v.peak_valid=panel_meter_active && v.running;
    if(v.peak_valid)for(unsigned i=0;i<LAYER_COUNT;i++)
        if(panel_pcm_peaks[i]>v.peak)v.peak=panel_pcm_peaks[i];
#ifdef MDMA_TARGET
    plat_unlock(mask);
#endif
    uint8_t p[VISUAL_PACKET_SIZE];
    visual_encode(p,visual_signal.token,v);
    return access_send(p,sizeof p);
}
#endif

enum { SAY_MAX=144, DESCRIPTION=640 };
static struct {
    uint32_t hello,changed,started;
    bool active,answer,where,private_page,collect,selected,keep,pending,continuation;
    unsigned used,sent,last_size,end,knob,focus_from,focus_to;
    char description[DESCRIPTION],last[DESCRIPTION];
} reader;

static bool access_private(void)
{
    return page==PAGE_ADVANCED && advanced_detail &&
           (advanced_row==ADV_WIFI || advanced_row==ADV_RADIO || advanced_row==ADV_BT);
}

static void reader_word(const char *text)
{
    if(!reader.collect || !text || !*text)return;
    if(text[0]=='B' && text[1]=='@')text="Buzios";
    unsigned n=reader.used;
    if(n && n<DESCRIPTION-1)reader.description[n++]=' ';
    while(*text && n<DESCRIPTION-1){
        if(text[0]=='O' && text[1]=='C' && text[2]=='T' && (text[3]=='+' || text[3]=='-')){
            const char *spoken=text[3]=='+'?"Octave plus":"Octave minus";
            while(*spoken && n<DESCRIPTION-1)reader.description[n++]=*spoken++;
            text+=4;
            continue;
        }
        unsigned c=(uint8_t)*text++;
        if(c==' ' && (!n || reader.description[n-1]==' '))continue;
        reader.description[n++]=c>=32 && c<=126?(char)c:' ';
    }
    reader.description[n]=0;
    reader.used=n;
}

static void reader_number(int value)
{
    char buf[13];
    unsigned n=sizeof buf,v=value<0?0u-(unsigned)value:(unsigned)value;
    buf[--n]=0;
    do{buf[--n]='0'+v%10u;v/=10u;}while(v);
    if(value<0)buf[--n]='-';
    reader_word(buf+n);
}

static void reader_session_bank(void)
{
    static const char *const slots[]={"LFO A","LFO B","LFO C","LFO D"};
    reader_word(knob_bank==BANK_LFO?slots[lab_slot]:bank_names[knob_bank]);
}

/* Never collect displayed text from radio setup. Give the position and
 * action without revealing a device identifier, network, file or code. */
static void reader_private_summary(void)
{
    if(advanced_row==ADV_BT){
        reader_word("Bluetooth");
#if MDMA_BLE_INTEROP_LAB
        reader_word(bt_role==BT_MIDI?"BLE MIDI in and out":bt_role==BT_HEADPHONES?"Headphones":"Audio input");
#else
        reader_word(bt_role==BT_MIDI?"BLE MIDI input":bt_role==BT_HEADPHONES?"Headphones":"Audio input");
#endif
        reader_word(bt_status());
        reader_word("Octave plus enable or pair. Envelope disables.");
    }else if(advanced_row==ADV_RADIO){
        static const char *const names[]={"Browser","Nightride","F I P","F I P Electro","Stop audio","F I P Jazz","FIP Groove","Chillsynth","R M F F M","Datawave","Allow one backup for thirty seconds","Search stations"};
        reader_word("Radio");
#ifdef MDMA_NATIVE_UI_LAB
        if(native_radio_ui.mode){
#ifdef MDMA_NATIVE_ISOLATED_BENCH
            reader_word("Isolated radio test");
#else
            reader_word("Native radio lab");
#endif
            reader_word("Radio volume");reader_number(mdma_radio_level);
            const char *label=mdma_native_lab_label(mdma_native_ui_choice_at(native_radio_ui.index));
            if(label){reader_word("Selected");reader_word(label);}
            const char *playing=mdma_native_lab_label(mdma_native_ui_current());
            if(mdma_native_ui_running()&&playing){reader_word("Current station");reader_word(playing);}
            if(mdma_native_ui_running())reader_word(mdma_native_ui_capture_ready()?
                (creative_input()?"Radio live. Choose radio input in sampler.":"Radio input live. Rec opens sampler."):"Radio input not yet live.");
            const char *reason=mdma_native_ui_reason();
            if(reason)reader_word(reason);
            reader_word(mdma_native_ui_retry_pending()?"Retry waiting":mdma_native_ui_retry_on()?"Auto retry on":"Auto retry off");
            reader_word(mdma_native_ui_ready()?"Octave plus choose. Envelope stop.":"Qualified lab trust required.");
            return;
        }
#endif
        if(radio_screen==RADIO_KEYBOARD){
            reader_word("Station search. Query text is hidden. Select character. Octave plus insert. Select button search.");
            return;
        }
        if(radio_screen==RADIO_RESULTS){
            unsigned status=hub_search_status();
            if(status==HUB_SEARCH_READY){
                reader_number(hub_search_total());reader_word("found");
                if(hub_search_count()){
                    reader_word("Visible results");reader_number(hub_search_count());
                    reader_word("Selected result");reader_number(radio_row+1);
                    reader_word("Octave plus play. Octave minus back.");
                }
            }else reader_word(status==HUB_SEARCH_WAIT?"Searching":"Directory unavailable. Octave minus back.");
            return;
        }
        reader_word("Radio volume");reader_number(mdma_radio_level);
        reader_word(!hub_active()?(net.state==NET_CONNECTED && net.ip?"Octave plus start Radio":"Octave plus open Wi-Fi"):
                    hub_connected()?"Browser connected":"Waiting for browser. Code hidden.");
        if(hub_active()){
            reader_word(names[radio_choice]);
            reader_word("Octave plus choose. Envelope closes Radio.");
        }
    }else{
        reader_word("Wi-Fi");
        if(net.screen==NET_PASS || net.screen==NET_NAME){
            reader_word(net.screen==NET_PASS?"Private password entry":"Private network name entry");
            reader_word(net.key==NET_DONE?"Done":net.key==NET_DEL?"Delete":"Character hidden");
            reader_word("Length");reader_number(net.len);
        }else if(net.screen==NET_ACTION){
            reader_word(net.key==0?"Join":net.key==1?"Edit password":"Forget");
        }else if(net.screen==NET_FORGET)reader_word("Forget network? Octave plus confirm.");
        else{
            reader_word(net.state==NET_CONNECTED?"Connected":net.active?"Enabled":"Off");
            if(net.row==0)reader_word("Scan networks");
            else if(net.row==1)reader_word("Enter network name");
            else if(net.row==2)reader_word(net.active?"Turn off":"Turn on");
            else if(net.state==NET_CONNECTED && net.row==NET_WEB_ROW)
                reader_word("Open Radio");
            else if(net.state==NET_CONNECTED && net.row==NET_UDP_ROW)
                reader_word(!hub_active() && net.audio?"Stop UDP audio":"Receive UDP audio from a computer. Requires a sender.");
            else{
                unsigned i=net.row-network_first_ssid();
                if(i<net.count){
                    reader_word(net.items[i].slot>=0?"Saved network":"Available network");
                    reader_number(i+1);
                }
            }
        }
    }
    if(advanced_row==ADV_WIFI && net.notice)reader_word(net.notice);
    reader_word("Octave minus back.");
    reader.collect=false;
}

static void reader_focus(unsigned knob,bool start);

static void reader_begin(const char *title)
{
    if(!reader.active)return;
    reader.collect=true;
    reader.selected=false;
    reader.used=reader.focus_from=reader.focus_to=0;
    reader.keep=global_confirmation || save_confirm || safe_boot;
    if(access_private()){reader_private_summary();return;}
    if(help_visible)reader_word("Help.");
    if(page==PAGE_HOME && !help_visible)reader_word("List.");
    if(page==PAGE_SEQ && !help_visible)reader_word("Sequencer");
    else reader_word(title);
    if(page==PAGE_ADVANCED && advanced_detail && !help_visible)
        reader_word(advanced_row==ADV_DYNAMICS?"Ducking":advanced_row==ADV_USB || advanced_row>=ADV_SAMPLER?"":router_name());
    if(page==PAGE_LAB && lab_tab==LAB_TUNE && !help_visible){
        reader_word("Selected pitch");reader_number(lab_pitch+1);
        reader_number(cents[lab_pitch]);reader_word("cents");
    }
    if(help_visible)return;
    if(safe_boot)reader_word("Safe mode. Writes disabled.");
    if(mix_page() && !vocal_typing && !mix_calibration && creative_deck()){
        reader_word("Deck Bluetooth");reader_number(creative_deck()-1);
        reader_word("percent. List, Sample, Record, knob 4.");
    }
    if(vocal_list()){
        if(vocal_typing){
            reader_word("City draft");
            reader_word(vocal_len?vocal_draft:"Empty");
            if(panel_event)reader_word(panel_event);
            reader_word("Selected");
        }else{
            reader_word("Vocal");
            reader_word(vocal_text);reader_word(vocal_modes[vocal_mode]);
            const bool on=vocal_mode==VOCAL_BEAT?vocal_beat_on:vocal_active==SAY_TEXT;
            reader_word(!mdma_session_muted && post_controls[POST_VOCAL].mix[MIX_VOL] && on?"On":"Off");
            reader_session_bank();
        }
        return;
    }
    if(sample_list()){
        reader_word("Sample");
        if(creative_state()==CREATIVE_CAPTURE){
            reader_word(creative_bar_waiting()?"Waiting for downbeat.":"Recording.");
            reader_word("Edit returns to Capture.");
            reader_session_bank();
            return;
        }
        if(!creative_ready()){
            reader_word(sample_playback_label());
            reader_session_bank();
            reader_word(page==PAGE_STAGE?"Empty. Sel toggles static view, record opens Scope. Edit opens Capture.":
                        page==PAGE_MIX?"Empty. Sel opens Mix, record opens Store. Edit opens Capture.":
                        "Empty. Sel opens Radio. Record opens Capture. Edit opens Capture.");
            return;
        }
        reader_word(sample_playback_label());
        reader_word(!mdma_session_muted && post_controls[POST_SAMPLE].mix[MIX_VOL] &&
            creative_playing(creative_state())?"On":"Off");
        reader_session_bank();
        if(panel_event)reader_word(panel_event);
        return;
    }
    if(page==PAGE_HOME || page==PAGE_MIX || page==PAGE_STAGE || page==PAGE_FX ||
       page==PAGE_EDIT || page==PAGE_SEQ || page==PAGE_PERF || page==PAGE_LAB){
        if((page==PAGE_EDIT || (page==PAGE_LAB && (lab_tab==LAB_ENV || lab_tab==LAB_MATRIX))) && editor_post)reader_word(editor_post==1?"Sample":"Vocal");
        else if(page==PAGE_PERF && arp_target)reader_word(arp_target==ARP_SAMPLE?"Sample":"Vocal");
        else reader_word(layer_label[page==PAGE_SEQ?seq_layer:selected_layer]);
    }
    if(page==PAGE_HOME || page==PAGE_STAGE || page==PAGE_MIX || page==PAGE_FX){
        reader_word((groove_enabled || qa_running)?"Playing":"Stopped");
        reader_word("Tempo");
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
        const unsigned tempo=qa_source && qa_running?qa_tempo():groove_edits[active_city].bpm;
        if(tempo)reader_number(tempo);else reader_word("Unknown");
#else
        reader_number(qa_source && qa_running?qa_external_bpm:groove_edits[active_city].bpm);
#endif
        reader_word((listen_mask&(1u<<selected_layer))?
                    ((qa_ready_mask&(1u<<selected_layer))?"Enabled":"Disabled"):"Muted");
        reader_word("Variation");reader_number(layer_variation[active_city][selected_layer]+1);
        reader_word(bank_names[knob_bank]);
    }
    if(page==PAGE_MIDI)reader_word("Learn");
    if(page==PAGE_SEQ && held_seq_step<16){
        reader_word("Step");reader_number(held_seq_step+1);
    }
    if(page==PAGE_LAB && lab_tab==LAB_MATRIX){
        reader_word("Route");reader_number(lab_slot+1);
    }
    if(panel_event)reader_word(panel_event);
}

static void reader_text(int y,const char *text)
{
    if(!reader.collect || y<40 || !*text)return;
    if(help_visible || fx_picker || (page==PAGE_LAB && tool_menu)){
        if(help_visible || reader.selected || y>=215)reader_word(text);
        return;
    }
    if(vocal_typing && (y==141 || y>=215)){reader_word(text);return;}
    if(page==PAGE_HOME || page==PAGE_FX || page==PAGE_MIX || (page==PAGE_STAGE && !motion_menu))return;
    if(page==PAGE_SEQ && y>=69 && y<215)return;
    if(page==PAGE_LAB && lab_tab==LAB_TUNE && y<215)return;
    if(page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_VISUAL && !reader.where && y<215)return;
    if(page==PAGE_LAB && (lab_tab==LAB_SYSTEM || lab_tab==LAB_LIVE || lab_tab==LAB_SCOPE) &&
       !reader.where && y<215)return;
    if(page==PAGE_GLO || page==PAGE_SAVE || page==PAGE_MIDI || page==PAGE_MIX_TOOLS ||
       page==PAGE_EDIT || (page==PAGE_ADVANCED && !advanced_detail) ||
       (page==PAGE_LAB && (lab_tab==LAB_MATRIX || lab_tab==LAB_GROUPS))){
        if(!reader.selected && y<215)return;
    }
    if(text[0]=='<' || text[0]=='>')return;
    reader_word(text);
}

/* Capture the relevant part of a complete description. A turn speaks
 * just one control. WHERE can still repeat the whole page. */
static void reader_focus(unsigned knob,bool start)
{
    if(!reader.collect || reader.where || reader.knob!=knob+1)return;
    if(start)reader.focus_from=reader.used;
    else reader.focus_to=reader.used;
}

static void reader_finish(void)
{
    reader.collect=false;
    reader.knob=0;
    if(!reader.active || !reader.used)return;
    if(!reader.where && reader.used==reader.last_size &&
       !memcmp(reader.description,reader.last,reader.used))return;
    memcpy(reader.last,reader.description,reader.used+1);
    reader.last_size=reader.used;
    reader.sent=reader.focus_to?reader.focus_from:0;
    reader.end=reader.focus_to?reader.focus_to:reader.used;
    if(reader.last[reader.sent]==' ')reader.sent++;
    if(!reader.pending)reader.started=fm1_ms;
    reader.changed=fm1_ms;
    reader.pending=true;
    reader.continuation=false;
    if(reader.where || reader.keep)reader.changed-=120u;
    reader.where=false;
}

static bool reader_send(void)
{
    static const uint8_t hello[]={0xf0,0x7d,'S','R',1,1};
    if(reader.answer){
        static const char name[]="MDMA " APP_VER;
        uint8_t msg[sizeof hello+sizeof name+1];
        memcpy(msg,hello,sizeof hello);
        memcpy(msg+sizeof hello,name,sizeof name);
        msg[sizeof msg-1]=0xf7;
        if(access_send(msg,sizeof msg))reader.answer=false;
        return true;
    }
    if(!reader.pending || (fm1_ms-reader.changed<120u && fm1_ms-reader.started<500u))return false;
    unsigned size=reader.end-reader.sent;
    if(size>SAY_MAX){
        size=SAY_MAX;
        while(size && reader.last[reader.sent+size]!=' ')--size;
        if(!size)size=SAY_MAX;
    }
    uint8_t msg[SAY_MAX+7]={0xf0,0x7d,'S','R',16};
    msg[5]=reader.continuation?0:reader.keep?2:1;
    memcpy(msg+6,reader.last+reader.sent,size);
    msg[6+size]=0xf7;
    if(access_send(msg,size+7)){
        reader.continuation=true;
        reader.sent+=size;
        if(reader.last[reader.sent]==' ')reader.sent++;
        reader.pending=reader.sent<reader.end;
    }
    return true;
}

static bool access_request(const uint8_t *p,unsigned n)
{
#ifdef MDMA_VISUAL_MIDI_LAB
    if(visual_request(&visual_signal,p,n,fm1_ms))return true;
#endif
    if(mobile_request(p,n) || map_request(p,n))return true;
    if(n<4 || p[0]!=0x7d)return false;
    if(p[1]=='S' && p[2]=='R'){
        if(n==5 && p[3]==1 && p[4]==1){
            if(!reader.active)reader.where=true;
            reader.active=reader.answer=true;
            reader.hello=fm1_ms;
        }else if(n==4 && p[3]==2)memset(&reader,0,sizeof reader);
        else if(n==4 && p[3]==3 && reader.active)reader.where=true;
        if(reader.where)panel_show();
        return true;
    }
    if(p[1]=='B' && p[2]=='S'){
        if(n==6 && p[3]==0 && p[4]==2)mirror_start(p[5]&1,false);
        return true;
    }
    return false;
}

/* While LCD DMA runs, send at most one pending rectangle per millisecond.
 * No drawing or recursive polling from this path. */
static void access_drain(void)
{
    static uint32_t previous;
    if(!mirror.active || mirror.read==mirror.write || previous==fm1_ms ||
       access_private() || mirror_expired())return;
    previous=fm1_ms;
    mirror_send();
}

static void access_poll(bool connected)
{
    if(reader.active && (!connected || fm1_ms-reader.hello>=5000u))
        memset(&reader,0,sizeof reader);
    if(mirror.active && (!connected || mirror_expired())){
        mirror_stop();
    }
    bool hidden=access_private();
    mirror_private(hidden);
    if(reader.active && reader.private_page!=hidden){
        reader.private_page=hidden;
        reader.pending=false;
        reader.where=true;
        panel_show();
    }
    if(map_send(connected,hidden))return;
    if(reader.active && reader_send())return;
#ifdef MDMA_VISUAL_MIDI_LAB
    if(visual_send(connected,hidden))return;
#endif
    if(mirror.active)mirror_send();
}
#else
#define reader_focus(k,start) ((void)0)
#define reader_word(t) ((void)0)
#define reader_number(t) ((void)0)
#define reader_begin(t) ((void)0)
#define reader_text(y,t) ((void)0)
#define reader_finish() ((void)0)
#define mirror_region(x,y,w,h,p) ((void)0)
#endif
