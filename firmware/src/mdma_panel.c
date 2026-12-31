/* SPDX-License-Identifier: GPL-3.0-only */
#include "mdma_modes.h"
#include "mdma_creative.h"
static unsigned scene_choice;
static bool clear_armed;
enum { PAGE_HOME, PAGE_FX, PAGE_EDIT, PAGE_SEQ, PAGE_GLO, PAGE_SAVE, PAGE_SCL, PAGE_STAGE, PAGE_MIX, PAGE_PERF, PAGE_LAB, PAGE_MIX_TOOLS, PAGE_MIDI, PAGE_ADVANCED, PAGE_VOCAL_SEQ };
enum { LAB_MATRIX, LAB_ENV, LAB_TUNE, LAB_GROUPS, LAB_SCOPE, LAB_STUDIO, LAB_LIVE, LAB_COUNT, LAB_SYSTEM=LAB_COUNT };
static unsigned lab_tab,lab_slot,lab_pitch,lab_scene;
enum { REC_IDLE, REC_TAKE, REC_TOOL, REC_MAP };
enum { TOOL_HOLD_MS=350,LIVE_FX_HOLD_MS=250 };
static unsigned rec_gesture,tool_choice;
static bool tool_menu,motion_menu;
static uint32_t rec_at;
static unsigned page, selected_layer = 1;
static const char *const layer_label[6]={"DRUMS","BASS","PLUCK","LEAD","AMB","SPARKS"};

static const char *const mix_label[] = {"VOLUME", "PAN", "FILTER", "RESONANCE"};
enum { BANK_MIX, BANK_FX, BANK_EQ, BANK_SOUND, BANK_ENV, BANK_LFO, BANK_COLOR, BANK_COUNT };
static const char *const bank_names[BANK_COUNT+1]={
    "MIX","FX","EQ","SOUND","ENV","LFO","COLOR","STUDIO"};
static unsigned knob_bank,bank_return[BANK_COUNT],detail_return;
static unsigned fx_choice;
static bool fx_held,fx_used,fx_picker,glo_held,live_ready;
static uint32_t glo_at,glo_release_at;
static bool glo_tapped,glo_shortcut_used;
enum { HELP_HOLD_MS=500, GLO_DOUBLE_MS=330 };
static uint32_t fx_at,fx_tap_at,session_fx_at;
enum { FX_DOUBLE_MS=300, SESSION_FX_IDLE, SESSION_FX_DOWN, SESSION_FX_PENDING, SESSION_FX_SECOND };
static bool fx_tapped;
static unsigned fx_first_page,fx_first_bank,fx_next_bank,fx_next_return;
static unsigned session_fx_state,session_fx_layer;
static bool mix_page(void){return page==PAGE_HOME || page==PAGE_STAGE || page==PAGE_MIX;}
static const char *const fx_label[] = {"REVERB", "DELAY", "PHASER", "DRIVE"};
static bool panel_dirty = true, save_confirm,mix_calibration;
enum { MIX_LEVELS, MIX_SCOPE, MIX_STUDIO, MIX_STORE_A, MIX_RECALL_A,
       MIX_STORE_B, MIX_RECALL_B, MIX_TEST, MIX_TOOL_COUNT };
static unsigned mix_tool,tool_return=PAGE_HOME,scope_strip;
static bool sound_bank(void){return mix_page() && knob_bank==BANK_SOUND && !mix_calibration;}
static uint32_t audition_at;
static bool audition_held;
static unsigned card_updates;
static unsigned audition_buttons;
static bool take_active,record_monitor=true;
static uint16_t take_steps;
static bool map_static;
static uint32_t knob_previous_ms[4];
static int knob_sign[4];
static unsigned knob_peak[4],knob_total[4];
/* Encoder feel: the knob behaves like a wheel. Slow turns move one step per click. Only a sustained fast spin adds gain, and the gain follows a smoothed speed in clicks
 * per second, so it rises and falls gradually. There is no inertia after the knob is released. */
enum { KNOB_BASE_Q8 = 256, KNOB_MAX_Q8 = 5 * 256, KNOB_FAST_START = 36, KNOB_FAST_FULL = 135 };
static unsigned knob_speed[4];
static int32_t knob_frac[4];
static unsigned knob_context=~0u;
enum { GLO_CLOCK, GLO_SKIN, GLO_PALETTE, GLO_SYSTEM, GLO_CREATE, GLO_DELETE, GLO_RESET, GLO_MONITOR, GLO_SAVER, GLO_DELAY, GLO_SPEED, GLO_COLORS, GLO_STYLE, GLO_LAUNCH, GLO_WALLPAPER, GLO_SILENT, GLO_MIDI, GLO_ADVANCED, GLO_COUNT };
enum { GLO_DIALOG_NONE, GLO_DIALOG_LIMIT, GLO_DIALOG_FACTORY };
static unsigned global_confirmation;
static bool reset_all_cities;
static unsigned held_seq_step=16,held_seq_key,held_seq_lane,held_seq_slot,held_seq_city;
static bool shape_full,drum_solo;
static unsigned held_seq_layer,held_seq_variation,step_bank;
/* Values are also transmitted in the Hub status nibble. */
enum { SKIN_CLASSIC, SKIN_PRISMA, SKIN_FRACTAL, SKIN_COUNT };
static uint8_t panel_skin=SKIN_FRACTAL;
static const char *const skin_names[SKIN_COUNT]={"CLASSIC","PRISMA","FRACTAL"};
#include "mdma_display.h"
static unsigned edit_previous,edit_parameter,edit_layer;
static uint32_t edit_until;
static uint32_t held_seq_at;
static unsigned advanced_row,radio_choice;
#ifdef MDMA_NATIVE_UI_LAB
#include "mdma_native_ui.h"
#ifdef MDMA_NATIVE_ONLY_LAB
static NativeRadioUi native_radio_ui={.mode=1};
#else
static NativeRadioUi native_radio_ui;
#endif
#endif
enum { RADIO_MAIN,RADIO_KEYBOARD,RADIO_RESULTS };
static unsigned radio_screen,radio_key,radio_len,radio_row;
static bool advanced_detail,advanced_fx_menu,sample_fx_return;
enum { RADIO_BACK_MENU,RADIO_BACK_WIFI,RADIO_BACK_LIST };
static unsigned radio_back;
static bool wifi_from_radio;
static unsigned fx_menu_return=PAGE_HOME;
static unsigned advanced_selected[2]={ADV_BT,ADV_CITY_TEMPO};
static const uint8_t advanced_global_rows[]={
    ADV_BT,ADV_WIFI,ADV_RADIO,ADV_USB,ADV_DYNAMICS,ADV_SCENES,ADV_MIDI,ADV_MONITOR,ADV_BATTERY,ADV_FACTORY};
static const uint8_t advanced_fx_rows[]={
    ADV_CITY_TEMPO,ADV_CITY_SOUND,ADV_MIXER,ADV_EQ,ADV_FX,ADV_SAMPLER,ADV_VISUAL};

static const uint8_t *advanced_menu_rows(void)
{
    return advanced_fx_menu?advanced_fx_rows:advanced_global_rows;
}
static unsigned advanced_menu_count(void)
{
    return advanced_fx_menu?sizeof advanced_fx_rows:sizeof advanced_global_rows;
}
static unsigned advanced_menu_index(void)
{
    const uint8_t *rows=advanced_menu_rows();
    for(unsigned i=0;i<advanced_menu_count();i++)if(rows[i]==advanced_row)return i;
    return 0;
}
static void advanced_open_menu(bool city,unsigned back)
{
    sample_fx_return=false;
    advanced_selected[advanced_fx_menu]=advanced_menu_rows()[advanced_menu_index()];
    advanced_fx_menu=city;
    radio_back=RADIO_BACK_MENU;
    wifi_from_radio=false;
    if(city)fx_menu_return=back;
    advanced_row=advanced_selected[city];
    advanced_detail=false;
    page=PAGE_ADVANCED;
}
static void advanced_city_detail(unsigned row)
{
    if(!advanced_fx_menu || page!=PAGE_ADVANCED)advanced_open_menu(true,page==PAGE_ADVANCED?PAGE_HOME:page);
    advanced_selected[true]=advanced_row=row;
    advanced_detail=true;
}
enum { SOUND_BASS, SOUND_LEAD, SOUND_EDIT, SOUND_COUNT };
static unsigned city_sound_row;
static unsigned global_row, seq_layer, drum_lane, edit_row;
static bool edit_held, edit_used, help_visible;
static unsigned session_edit_focus;
static bool arp_session_blocked;
static uint32_t edit_at, seq_at, observed_city_switch;
static bool seq_held, seq_fill_gesture, seq_fired;
static int tempo_direction, tempo_start;
static uint32_t tempo_at;

static void panel_show(void);
static void tempo_cancel(void)
{
    if(tempo_direction && !tempo_manual[active_city]){
        groove_edits[active_city].bpm=tempo_start;
        groove_publish();
        panel_show();
    }
    tempo_direction=0;
}

static void gesture_end(void);
static const char *session_arp_block_reason(bool sample);
static unsigned city_turn(unsigned city, int32_t direction)
{
    static const unsigned order[] = {0, 2, 1, 3, 4, 5, 6, 7};
    const unsigned index = city < city_count ? order[city] : 0u;
    const int count = city_count;
    return order[(index + direction % count + count) % count];
}

static void panel_city_poll(void)
{
    if (queued_city >= CITY_COUNT) return;
    if (city_switch_serial != observed_city_switch || (!groove_enabled && !qa_running)) {
        observed_city_switch = city_switch_serial;
        gesture_end();
        tempo_cancel();city_select(queued_city,true);
        queued_city=CITY_COUNT;
        /* A review belongs to the city shown when it opened. */
        save_confirm=false;
        global_confirmation=0;
        panel_dirty = true;
    }
}

static unsigned before_break = GROOVE_ALL;
static bool all_layers_break;

static void panel_apply_layers(unsigned mask,bool stop_solo)
{
    for (unsigned layer = 0; layer < LAYER_COUNT; ++layer)
        if (!panel_mix[active_city][layer][MIX_VOL]) mask &= ~(1u << layer);
    if(preview_kit() || !(mask&GROOVE_DRUMS))draft.preview=false;
    if(stop_solo)sample_pattern.solo=0;
    qa_ready_mask = mask;
    if(!mask)gesture_end();
    if (mask) mix_break=all_layers_break=false;
    groove_enabled = !qa_source || qa_running ? mask : 0;
}

static void panel_set_layers(unsigned mask){panel_apply_layers(mask,true);}

/* Performance controls may edit the recall mask without punching through
 * OP11. MIDI clock continues independently of the audible layer mask. */
static unsigned panel_recall_layers(void)
{
    return all_layers_break && mdma_session_muted ? before_break : qa_ready_mask;
}

static void panel_edit_live_layers(unsigned mask)
{
    if(all_layers_break && mdma_session_muted)before_break=mask;
    else panel_apply_layers(mask,false);
}

static bool panel_all_layers_on(void)
{
    return qa_ready_mask || (!mdma_session_muted &&
                             (vocal_active || vocal_beat_on || creative_playing(creative_state())));
}

static void panel_all_layers(void)
{
    /* An individual synth can be live while Vocal/Sample remain muted.
     * OP11 must still turn that live mix off before the next recall. */
    if(mdma_session_muted && (all_layers_break || !qa_ready_mask)){
        if(all_layers_break)panel_apply_layers(before_break,false);
        mix_break=all_layers_break=false;
        mdma_session_muted=false;
        before_break=GROOVE_ALL;
    }else if(panel_all_layers_on()){
        before_break=qa_ready_mask;
        panel_apply_layers(0,false);
        mix_break=all_layers_break=true;
        mdma_session_muted=true;
    }else panel_set_layers(before_break);
}

static void panel_show(void)
{
    panel_dirty = true;
}

static void city_sound_turn(unsigned row,int32_t ticks)
{
    if(!(ticks&1) || row>=SOUND_EDIT)return;
    volatile uint8_t *mode=row==SOUND_BASS?&city_bass_alien[active_city]:&city_lead_alien[active_city];
    *mode^=1u;
    groove_publish();
    panel_show();
}
static bool contour_bank(unsigned bank)
{
    return bank==BANK_ENV || bank==BANK_LFO;
}

static void select_bank(unsigned bank)
{
    if(bank!=knob_bank){
        unsigned previous=knob_bank;
        if(contour_bank(bank) && contour_bank(previous)){
            previous=bank_return[previous];
            if(contour_bank(previous) || previous>=BANK_COUNT)previous=BANK_MIX;
        }
        bank_return[bank]=previous;
        knob_bank=bank;
        knob_context=~0u;
    }
    panel_show();
}

static void toggle_bank(unsigned bank)
{
    if(knob_bank!=bank){select_bank(bank);return;}
    unsigned previous=bank_return[bank];
    if(previous>=BANK_COUNT || (contour_bank(bank) && contour_bank(previous)))previous=BANK_MIX;
    knob_bank=previous;knob_context=~0u;panel_show();
}

static unsigned panel_edit_count(unsigned layer)
{
    return layer < LAYER_COUNT ? 4u : 0u;
}

static volatile uint32_t *panel_voice_edits(void)
{
    if(selected_layer!=3) return &city_voice_edit[active_city][selected_layer];
    return layer_origin[active_city][3] == active_city
        ? &city_lead_home[active_city] : &city_lead_borrowed[active_city];
}

static void panel_voice_edit(unsigned parameter, int32_t motion)
{
    volatile uint32_t *edits = panel_voice_edits();
    const unsigned shift = parameter * 6u;
    const int32_t value = lead_edit_detent(*edits, parameter);
    const int32_t changed = groove_adjust((uint8_t)(value + 20), motion, 0, 40) - 20;
    *edits = (*edits & ~(63u << shift)) | (((uint32_t)changed & 63u) << shift);
}

/* Stage and ARP use the same bar-quantized city selection. */
static void panel_turn_city(int32_t preset)
{
    tempo_cancel();
    const unsigned city=city_turn(queued_city<CITY_COUNT ? queued_city : active_city,preset);
    if(groove_enabled || qa_running)queued_city=city==active_city ? CITY_COUNT : city;
    else {gesture_end();city_select(city,true);}
    panel_show();
}

static unsigned panel_cycle(unsigned,int32_t,unsigned);
static unsigned panel_layer_turn(unsigned,int32_t);
static void panel_select_layer(unsigned);
static unsigned lcd_peak_us;
static const char *panel_event;
static uint32_t event_until;
static unsigned event_page;

static void panel_feedback(const char *message)
{
    panel_event=message;
    event_page=page;
    event_until=fm1_ms+1800u;
    panel_show();
}

static bool seq_browse;
static unsigned editor_post; /* zero for synth, otherwise POST index plus one */
static void editor_strip_turn(int32_t);
static unsigned session_lfo_index(unsigned knob)
{
    static const uint8_t order[]={2,3,1,0};
    return 4+4*lab_slot+order[knob];
}
#include "mdma_lab.c"
static void arp_strip_turn(int32_t);
#include "mdma_performance.c"
#include "mdma_router.h"
static unsigned session_effect_bank(void)
{
    if(knob_bank==BANK_SOUND)return ADV_COUNT;
    return knob_bank==BANK_FX?ADV_FX:knob_bank==BANK_EQ?ADV_EQ:ADV_MIXER;
}
static void session_fx_commit(void)
{
    session_fx_state=SESSION_FX_IDLE;
    select_bank(knob_bank<=BANK_EQ?(knob_bank+1)%3:BANK_MIX);
}

static bool session_mod_bank(void){return knob_bank==BANK_ENV || knob_bank==BANK_LFO;}

static volatile uint8_t *session_mod_value(unsigned layer,unsigned knob)
{
    return &session_mod[layer][knob_bank==BANK_LFO?session_lfo_index(knob):knob];
}

static bool session_effect_turn(unsigned layer,unsigned knob,int detents)
{
    if(session_mod_bank()){
        volatile uint8_t *value=session_mod_value(layer,knob);
        *value=groove_adjust(*value,detents,0,127);
        return true;
    }
    unsigned section=session_effect_bank();
    if(section==ADV_COUNT)return false;
    unsigned old=router_extra;
    router_extra=layer+1;
    router_turn(section,knob,detents);
    router_extra=old;
    return true;
}

#include "mdma_capture.h"
#include "mdma_usb.h"
#include "mdma_bluetooth.h"
#include "mdma_ble.h"
#include "mdma_midi_monitor.h"
#include "mdma_bluetooth_tx.h"
enum { BT_RECEIVE, BT_MIDI, BT_HEADPHONES, BT_ROLES };
static unsigned bt_role,bt_pick;
static const char *bt_status(void)
{
    if(bt_role==BT_MIDI)return mdma_ble_connected()?"CONNECTED":mdma_ble_enabled()?"ADVERTISING":"OFF";
    if(bt_role==BT_HEADPHONES)return mdma_source_status();
    return mdma_bt_status();
}
static unsigned bt_devices(void)
{
    char name[17];
    unsigned n=0;
    while(n<8 && mdma_source_found(n,name))n++;
    return n;
}
#include "mdma_network.h"
static char radio_text[HUB_QUERY_MAX+1];
static const char radio_chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -.'";
enum { RADIO_KEY_DONE=sizeof radio_chars-1,RADIO_KEY_DEL=RADIO_KEY_DONE+1 };
#if !MDMA_NETWORK
static unsigned mdma_radio_level=100,mdma_radio_peak;
#endif
#include "mdma_sample_panel.h"
static void panel_preset_only(void);
#include "mdma_vocal_panel.h"
#include "mdma_glo_settings.h"
#include "mdma_link.h"
static MdmaLink deck_link;
#if defined(MDMA_TARGET) || defined(MDMA_LINK_TEST)
static bool deck_link_usb_ready(void);
#else
static bool deck_link_usb_ready(void){return false;}
#endif

#include "mdma_lcd.c"

static void reader_knob(unsigned k)
{
#if defined(MDMA_TARGET) || defined(MDMA_ACCESS_TEST)
    if(reader.active)reader.knob=k+1;
#else
    (void)k;
#endif
}

static unsigned panel_cycle(unsigned current, int32_t turn, unsigned count)
{
    return (unsigned)((int32_t)current + turn % (int32_t)count + (int32_t)count) % count;
}

static unsigned panel_layer_turn(unsigned layer, int32_t turn)
{
    unsigned i = 0;
    while (layer_order[i] != layer) ++i;
    return layer_order[panel_cycle(i, turn, LAYER_COUNT)];
}

static void panel_select_layer(unsigned layer)
{
    if((sample_focus || vocal_focus) && knob_bank==BANK_SOUND)select_bank(BANK_MIX);
    sample_focus=vocal_focus=false;router_extra=0;
    if (layer != selected_layer) edit_row = 0;
    selected_layer = layer;
}

/* Keep the synth index in bounds while the two session strips have focus. */
static void panel_strip_turn(int32_t delta,bool keep_sound)
{
    unsigned row=0;
    while(row<LIST_COUNT && !list_selected(list_layer(row)))++row;
    const unsigned layer=list_layer(panel_cycle(row,delta,LIST_COUNT));
    if(layer<LAYER_COUNT)panel_select_layer(layer);
    else{
        vocal_focus=layer==LAYER_COUNT+POST_VOCAL;
        sample_focus=!vocal_focus;
        if(knob_bank>BANK_EQ && !session_mod_bank())select_bank(BANK_MIX);
    }
    if(keep_sound)select_bank(BANK_SOUND);
    tempo_cancel();panel_event=0;
}

/* The reference maps the eleven raised keys, left to right, to four
 * scenes, six layers and ALL LAYERS. Internal layer indices follow MIDI. */
static int panel_key(unsigned key)
{
    glo_tapped=false;
    if(vocal_typing)return 1;
    for(unsigned i=0;i<16;i++)if(sample_keys[i]==key){
        if(page==PAGE_PERF && arp_target){
            if(active_city==arp_city && !arp_session_blocked){
                if(arp_on)arp_keys|=1u<<i;
                else arp_session_note(i);
            }
            return 1;
        }
        if(seq_browse)return 1;
        if(page==PAGE_VOCAL_SEQ){vocal_seq_hit(i);return 1;}
        if(vocal_list()){vocal_send(SAY_TEXT,key<25?key:24);return 1;}
        if(page==PAGE_GLO && i==15){panel_all_layers();panel_show();return 1;}
        if(page==PAGE_ADVANCED){
            if(sample_editor() && sample_bank==SAMPLE_STEPS){
                if(!glo_held)sample_toggle(i);
                return 1;
            }
            if(advanced_detail && router_extra==2 &&
               (advanced_row==ADV_MIXER || advanced_row==ADV_FX || advanced_row==ADV_EQ)){
                vocal_send(SAY_TEXT,key<25?key:24);return 1;
            }
        }
        return 0;
    }
    /* Settings and network editors do not use performance shortcuts.
     * Capture, Sample editor and Vocal steps keep the live raised keys. */
    if(page==PAGE_ADVANCED && !sample_editor())return 1;
    static const uint8_t raised[] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
    for (unsigned i = 0; i < sizeof raised; ++i) {
        if (raised[i] != key) continue;
        if(i==10){
            panel_all_layers();
        }else if(((page==PAGE_SEQ && seq_layer==0) || (page==PAGE_LAB && lab_tab==LAB_GROUPS)) && i>=4){
            unsigned bit=1u<<(i-4);
            panel_event=0;
            drum_mutes=drum_solo?(63u^bit):drum_mutes^bit;
        } else if (i < 4) {
            if(page==PAGE_PERF){perf_focus=PERF_PLAY;panel_event=0;}
            if(page==PAGE_LAB && lab_tab==LAB_GROUPS)lab_scene=i;
            if(page==PAGE_SEQ && i!=groove_edits[active_city].scene)draft.preview=draft.ready=false;
            select_scene(active_city,i);
            groove_publish();
        } else {
            if (page != PAGE_SEQ && page != PAGE_EDIT && page != PAGE_PERF && page!=PAGE_LAB &&
                page!=PAGE_VOCAL_SEQ && !sample_editor())
                panel_select_layer(layer_order[i-4]);
            const unsigned layer=layer_order[i-4],bit=1u<<layer;
            if(mix_page() && all_layers_break && mdma_session_muted){
                /* An explicit stage key starts just that synth from OFF.
                 * Keep Vocal/Sample muted, without changing their transport.
                 * A zero-volume layer must not break the mute. */
                if(panel_mix[active_city][layer][MIX_VOL]){
                    before_break=GROOVE_ALL;
                    panel_apply_layers(bit,false);
                }
            }else panel_edit_live_layers(panel_recall_layers() ^ bit);
        }
        panel_show();
        return 1;
    }
    return 0;
}

#if MDMA_USB_LEAD_LAB
static void panel_clock(int direction)
{
    const unsigned current=ble_clock_leader?3:qa_source;
    const unsigned next=panel_cycle(current,direction,4);
    if(next==current)return;
    if(next==3){
        if(groove_enabled || qa_running || sample_pattern.solo){
            panel_feedback("STOP BEFORE USB LEAD");return;
        }
        qa_source=qa_ticks=qa_clock_count=qa_beat_count=0;
        qa_clock_seen=false;
        ++qa_start_serial;
        ble_clock_leader=1;
        return;
    }
    ble_clock_leader=0;
#elif MDMA_BLE_INTEROP_LAB
static void panel_clock_turn(int direction,bool ble_available)
{
    /* BLE follower and leader are explicit session-only choices. The
     * leader keeps native transport internal and waits for a real downbeat. */
    const unsigned current=ble_clock_leader?4:qa_source;
    if(!direction)return;
    const unsigned start=!ble_available && current>=3?(direction>0?2:0):current;
    const unsigned next=panel_cycle(start,direction,ble_available?5:3);
    if(next==current)return;
    if(next==4){
        ble_clock_leader=1;
        if(qa_source){
            qa_source=qa_running=groove_enabled=qa_ticks=0;
            qa_clock_count=qa_beat_count=0;
            qa_clock_seen=false;
            ++qa_start_serial;
            panel_set_layers(0); /* don't start a local groove on role change */
        }
        return;
    }
    ble_clock_leader=0;
#else
static void panel_clock(int direction)
{
    const unsigned next = panel_cycle(qa_source, direction, 3);
#endif
    if (next == qa_source) return;
    qa_source = next;
    qa_running=groove_enabled=qa_ticks=0;
    qa_clock_count=qa_beat_count=0;
    qa_clock_seen=false;
    ++qa_start_serial;
    panel_set_layers(qa_ready_mask);
}
#if MDMA_BLE_INTEROP_LAB
static void panel_clock(int direction){panel_clock_turn(direction,mdma_ble_enabled());}
#endif

#include "mdma_cities.c"

static void panel_adjust_global(int32_t direction)
{
    switch (global_row) {
    case GLO_PALETTE:{
        uint8_t *choice=&palette_override;
        *choice=panel_cycle(*choice,direction,PALETTE_COUNT+1);
        break;
    }
    case GLO_SKIN: panel_skin=panel_cycle(panel_skin,direction,SKIN_COUNT); break;
    case GLO_CLOCK: panel_clock(direction); break;
    case GLO_SAVER: case GLO_DELAY: case GLO_SPEED: case GLO_COLORS: case GLO_STYLE: case GLO_WALLPAPER: case GLO_SILENT:
        if(safe_boot){panel_feedback("SAFE BOOT");return;}
        if(global_row==GLO_SAVER)saver_on^=direction&1;
        if(global_row==GLO_DELAY)saver_time=panel_cycle(saver_time,direction,5);
        if(global_row==GLO_SPEED)saver_speed=panel_cycle(saver_speed,direction,3);
        if(global_row==GLO_COLORS)saver_color=panel_cycle(saver_color,direction,3);
        if(global_row==GLO_STYLE)saver_style=panel_cycle(saver_style,direction,SAVER_STYLES);
        if(global_row==GLO_WALLPAPER)wallpaper_style=panel_cycle(wallpaper_style,direction,WALL_STYLES);
        if(global_row==GLO_SILENT)silent_startup^=direction&1;
        display_changed=fm1_ms;display_error=false;
        break;
    case GLO_MONITOR: if(direction&1)record_monitor=!record_monitor; break;
    case GLO_RESET: reset_all_cities ^= (unsigned)direction & 1u; break;
    default: return;
    }
    panel_show();
}

static void panel_global_press(int32_t direction)
{
    if(global_row==GLO_LAUNCH){
        if(direction>0){
            if(safe_boot)panel_feedback("SAFE BOOT");
            else saver_requested=true;
        }
        return;
    }
    if(global_row==GLO_ADVANCED){
        if(direction>0){
            advanced_open_menu(false,PAGE_GLO);
            panel_show();
        }
        return;
    }
    if(global_row==GLO_MIDI){
        if(direction>0){page=PAGE_MIDI;learn_armed=false;panel_show();}
        return;
    }
    if (global_row == GLO_SYSTEM) {
        if (direction > 0) {
            page = PAGE_LAB;
            lab_tab = LAB_SYSTEM;
            system_details=false;
            panel_show();
        }
        return;
    }
    const bool action = global_row == GLO_CREATE || global_row == GLO_DELETE || global_row == GLO_RESET;
    if (global_confirmation && (direction < 0 || global_confirmation <= GLO_DIALOG_FACTORY)) {
        global_confirmation = 0;
    } else if (!action) {
        panel_adjust_global(direction);
    } else if (direction > 0) {
        if (global_confirmation == global_row + 1u) {
            if (global_row == GLO_CREATE) panel_create_city();
            if (global_row == GLO_DELETE) panel_delete_city();
            if (global_row == GLO_RESET) panel_factory_reset();
            global_confirmation = 0;
            page = PAGE_HOME;
        } else if (global_row == GLO_CREATE && city_count >= CITY_COUNT) {
            global_confirmation = GLO_DIALOG_LIMIT;
        } else if (global_row == GLO_DELETE && active_city < FACTORY_COUNT) {
            global_confirmation = GLO_DIALOG_FACTORY;
        } else {
            global_confirmation = global_row + 1u;
        }
    }
    panel_show();
}

#include "mdma_seq_edit.c"

static int32_t panel_knob_motion(unsigned knob,int32_t motion,bool editing)
{
    const int32_t detents = motion < -43 ? -43 : motion > 43 ? 43 : motion;
    const unsigned magnitude=detents<0?-detents:detents;
    const int sign=detents<0?-1:1;
    int32_t gain=KNOB_BASE_Q8;
    const unsigned elapsed=fm1_ms-knob_previous_ms[knob];
    if(sign!=knob_sign[knob] || elapsed>250u){knob_speed[knob]=0;knob_frac[knob]=0;}
    else{
        const unsigned dt=elapsed?elapsed:1u, instant=magnitude*1000u/dt;
        knob_speed[knob]=(knob_speed[knob]*3u+(instant>400u?400u:instant))/4u;
    }
    knob_previous_ms[knob]=fm1_ms;knob_sign[knob]=sign;
    knob_total[knob]+=magnitude;if(magnitude>knob_peak[knob])knob_peak[knob]=magnitude;
    /* EQ is always one dB per click. A slow turn can reach every value,
     * including center pan. Only a sustained turn accelerates. */
    if(!editing && knob_bank==BANK_EQ)return detents;
    const unsigned start=editing?KNOB_FAST_START:10u,full=editing?KNOB_FAST_FULL:80u;
    if(knob_speed[knob]>start){
        const unsigned speed=knob_speed[knob]<full?knob_speed[knob]:full;
        const unsigned range=editing?(KNOB_MAX_Q8-KNOB_BASE_Q8)/3u:9u*256u;
        gain+=(speed-start)*range/(full-start);
    }
    const int32_t accumulated=knob_frac[knob]+detents*gain;
    int32_t step=accumulated/256;
    knob_frac[knob]=accumulated-step*256;
    return step;
}

static void panel_begin_edit(void)
{
    if(edit_held || glo_held)return;
    gesture_cancelled=false;
    edit_held=true;
    edit_used=panel_modal();
    edit_at=fm1_ms;
}

static void panel_begin_fx(void)
{
    if(fx_held || edit_held || glo_held || mix_calibration || !mix_page() || panel_modal())return;
    gesture_cancelled=fx_used=false;
    fx_held=true;fx_choice=knob_bank;fx_at=fm1_ms;
}

static void panel_preset_only(void)
{
    const int32_t presets=fm1_enc_take(ENC_PRESETS);
    if(presets)panel_turn_city(presets);
}

static bool deck_link_focus(void)
{
    return page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_USB &&
           !safe_boot && !fx_held && !panel_modal();
}

/* Walk the display order without passing a session index to synth editors. */
static unsigned strip_next(unsigned current,int32_t delta)
{
    unsigned row=0;
    while(row<LIST_COUNT && list_layer(row)!=current)++row;
    return list_layer(panel_cycle(row,delta,LIST_COUNT));
}

static void editor_strip_turn(int32_t delta)
{
    unsigned next=strip_next(editor_post?LAYER_COUNT+editor_post-1:selected_layer,delta);
    editor_post=next<LAYER_COUNT?0:next-LAYER_COUNT+1;
    if(!editor_post)panel_select_layer(next);
    if(page==PAGE_EDIT)edit_row=0;
    panel_event=0;
}

static bool session_seq_hold,session_seq_moved;
static void seq_strip_turn(int32_t delta)
{
    if(held_seq_step<16 && page==PAGE_SEQ)return;
    unsigned current=page==PAGE_VOCAL_SEQ?LAYER_COUNT+POST_VOCAL:
        sample_editor()?LAYER_COUNT+POST_SAMPLE:seq_layer;
    unsigned next=strip_next(current,delta);
    if(current==next)return;
    draft.ready=draft.preview=drum_solo=false;
    clear_armed=false;panel_event=0;
    if(sample_editor()){advanced_detail=advanced_fx_menu=sample_return_radio=false;}
    seq_browse=next>=LAYER_COUNT;
    vocal_focus=next==LAYER_COUNT+POST_VOCAL;
    sample_focus=next==LAYER_COUNT+POST_SAMPLE;
    if(vocal_focus){page=PAGE_VOCAL_SEQ;vocal_step=0;}
    else if(sample_focus){
        sample_open(SAMPLE_STEPS);
        if(!creative_ready())panel_feedback("CAPTURE AUDIO FIRST");
    }else{page=PAGE_SEQ;seq_layer=next;}
    panel_show();
}

static void panel_scan_knobs(void)
{
    if(!deck_link_focus())mdma_link_disarm(&deck_link);
    const int32_t select=fm1_enc_take(ENC_SELECT);
    if(select){
        glo_tapped=fx_tapped=false;
        if(!fx_held)session_fx_state=SESSION_FX_IDLE;
        if(vocal_list() || sample_list())audition_buttons=0;
    }
    if(glo_held || fx_held){
        if(fx_held && select && !glo_held && !fx_used){
            fx_picker=true;live_ready=false;
            session_fx_state=SESSION_FX_IDLE;
            fx_choice=panel_cycle(fx_choice,select,(sample_list() || vocal_list())?BANK_LFO+1:BANK_COUNT+1);
            panel_show();
        }
        fm1_enc_take(ENC_ALGORITHM);fm1_enc_take(ENC_PRESETS);
        for(unsigned k=0;k<4;k++){
            int motion=fm1_enc_take(ENC_KNOB1+k);
            if(motion && fx_held && !glo_held && !fx_picker){
                fx_tapped=false;session_fx_state=SESSION_FX_IDLE;
                reader_knob(k);gesture_turn(k,motion);
            }
        }
        return;
    }
    if(page==PAGE_MIX && mix_calibration){
        fm1_enc_take(ENC_ALGORITHM);fm1_enc_take(ENC_PRESETS);
        for(unsigned k=0;k<4;k++){
            const int motion=fm1_enc_take(ENC_KNOB1+k);
            if(motion){panel_knob_motion(k,motion,false);panel_show();}
        }
        return;
    }
    if(seq_browse && page!=PAGE_VOCAL_SEQ && !sample_editor())seq_browse=false;
    if(seq_browse){
        if(select){
            if(session_seq_hold)session_seq_moved=true;
            seq_strip_turn(select);
        }
        int mode=fm1_enc_take(ENC_ALGORITHM);
        if(mode && seq_browse){
            if(vocal_focus)vocal_change_mode(mode);
            else sample_choose_playback(mode);
        }
        panel_preset_only();
        for(unsigned k=0;k<4;k++){
            int d=fm1_enc_take(ENC_KNOB1+k);
            if(k==3 && d && !select && seq_browse)seq_strip_turn(d);
        }
        return;
    }
    if(session_seq_hold && page!=PAGE_SEQ && page!=PAGE_VOCAL_SEQ && !sample_editor())session_seq_hold=false;
    if(select && (session_seq_hold || (page==PAGE_SEQ && seq_held && !seq_fill_gesture))){
        session_seq_moved=session_seq_hold=true;
        seq_held=false;seq_fired=true;
        seq_strip_turn(select);
        return;
    }
    if(vocal_typing){vocal_knobs(select);return;}
    if(page==PAGE_VOCAL_SEQ){
        if(select && vocal_mode==VOCAL_BEAT){vocal_step=panel_cycle(vocal_step,select,16);panel_show();}
        int mode=fm1_enc_take(ENC_ALGORITHM);
        if(mode)vocal_change_mode(mode);
        panel_preset_only();
        vocal_knobs(0);
        return;
    }
    if(page==PAGE_ADVANCED && advanced_detail){
        if(advanced_row==ADV_FACTORY){
            fm1_enc_take(ENC_ALGORITHM);fm1_enc_take(ENC_PRESETS);
            for(unsigned k=0;k<4;k++)fm1_enc_take(ENC_KNOB1+k);
            return;
        }
        const bool layer_controls=advanced_row==ADV_MIXER || advanced_row==ADV_FX || advanced_row==ADV_EQ;
        const int32_t mode=fm1_enc_take(ENC_ALGORITHM);
        const int32_t selection=layer_controls?
            select%(int32_t)LIST_COUNT+mode%(int32_t)LIST_COUNT:select;
        if(selection){
            if(advanced_row==ADV_MONITOR)monitor_view=panel_cycle(monitor_view,selection,MON_END);
            else if(advanced_row==ADV_CITY_SOUND)city_sound_row=panel_cycle(city_sound_row,selection,SOUND_COUNT);
            else if(advanced_row==ADV_SAMPLER){
                if(sample_bank==SAMPLE_STEPS){
                    if(sample_pattern.mode==SAMPLE_USER)sample_step=panel_cycle(sample_step,selection,16);
                }
                else if(sample_bank==SAMPLE_CAPTURE)sample_choose_format(selection);
                else if(sample_bank==SAMPLE_SOUND && !creative_bar()){
                    unsigned next=CREATIVE_LOOP+panel_cycle(sample_sound_mode()-CREATIVE_LOOP,selection,3);
                    if(creative_playing(creative_state()) && sample_playback!=SAMPLE_PUNCH)sample_apply(next);
                    else sample_last=next;
                }
                clear_armed=false;
            }else if(advanced_row==ADV_SCENES)scene_choice=panel_cycle(scene_choice,selection,FLOW_COUNT);
            else if(advanced_row==ADV_WIFI)network_turn(selection);
            else if(advanced_row==ADV_RADIO){
                if(radio_screen==RADIO_KEYBOARD)radio_key=panel_cycle(radio_key,selection,RADIO_KEY_DEL+1);
                else if(radio_screen==RADIO_RESULTS){
                    unsigned count=hub_search_count();
                    if(count)radio_row=panel_cycle(radio_row,selection,count);
                }
#ifdef MDMA_NATIVE_UI_LAB
                else if(native_radio_ui.mode)nui_turn(&native_radio_ui,selection);
#endif
                else if(hub_active())radio_choice=panel_cycle(radio_choice,selection,HUB_COUNT+1);
            }
            else if(advanced_row==ADV_BT){
                if(mdma_source_busy()){
                    unsigned count=bt_devices();
                    if(count)bt_pick=panel_cycle(bt_pick,selection,count);
                }else if(!mdma_bt_busy() && !mdma_ble_enabled()){
                    bt_role=panel_cycle(bt_role,selection,BT_ROLES);
                    bt_pick=0;
                }else panel_feedback("ENV DISABLE FIRST");
            }else if(advanced_row!=ADV_USB && advanced_row!=ADV_DYNAMICS && advanced_row!=ADV_CITY_TEMPO && advanced_row!=ADV_BATTERY){
                /* Use the LIST order without changing stored post-layer IDs. */
                const unsigned current=router_layer();
                unsigned row=0;
                while(row<LIST_COUNT && list_layer(row)!=current)++row;
                const unsigned next=list_layer(panel_cycle(row,selection,LIST_COUNT));
                if(next<LAYER_COUNT)panel_select_layer(next);
                else router_extra=1+next-LAYER_COUNT;
            }
            panel_show();
        }
        if(mode && advanced_row==ADV_SAMPLER){
            if(sample_bank==SAMPLE_STEPS){sample_change_mode(mode);panel_show();}
            else if(sample_bank==SAMPLE_CAPTURE){
                if(creative_state()!=CREATIVE_CAPTURE){sample_turn(sample_capture_loop?1:0,mode);panel_show();}
            }else sample_choose_format(mode);
        }else if(advanced_row==ADV_CITY_SOUND)city_sound_turn(city_sound_row,mode);
        panel_preset_only();
        if(advanced_row==ADV_USB){
            const int play=fm1_enc_take(ENC_KNOB1);
            const int record=fm1_enc_take(ENC_KNOB2);
            const int arm=fm1_enc_take(ENC_KNOB3);
            fm1_enc_take(ENC_KNOB4);
            if(record){reader_knob(1);capture_source=panel_cycle(capture_source,record,CAP_COUNT);}
            if(arm){
                reader_knob(2);
                if(arm<0)mdma_link_disarm(&deck_link);
                else if(deck_link_focus() && deck_link_usb_ready()){
                    mdma_link_disarm(&deck_link);
                    deck_link.armed=true;
                }else mdma_link_disconnect(&deck_link);
                /* A simultaneous K1 detent is not applied in either mode. */
            }else if(play){
                reader_knob(0);
                if(!mdma_link_detent(&deck_link,play,deck_link_usb_ready()))
                    mdma_usb_level=groove_adjust(mdma_usb_level,play,0,100);
            }
            if(play || record || arm)panel_show();
            return;
        }
        for(unsigned k=0;k<4;k++){
            int delta=fm1_enc_take(ENC_KNOB1+k);
            if(!delta)continue;
            if((advanced_row>=ADV_MIXER && advanced_row<=ADV_DYNAMICS) ||
               advanced_row==ADV_SAMPLER || advanced_row==ADV_SCENES ||
               (advanced_row==ADV_CITY_TEMPO && k<3))reader_knob(k);
            if(advanced_row==ADV_MONITOR && !k)monitor_port=panel_cycle(monitor_port,delta,MON_PORTS);
            else if(advanced_row==ADV_SAMPLER){
                sample_turn(k,delta);
            }else if(advanced_row==ADV_SCENES)
                flow_controls[k]=groove_adjust(flow_controls[k],delta,flow_low[k],flow_high[k]);
            else if(advanced_row==ADV_CITY_TEMPO){
                if(!k)tempo_manual[active_city]^=(unsigned)delta&1;
                else if(k==1){
                    volatile GrooveEdit *edit=&groove_edits[active_city];
                    edit->bpm=groove_adjust(edit->bpm,delta,60,240);
                    groove_publish();
                }else if(k==2){
                    city_swing[active_city]=groove_adjust(city_swing[active_city],delta,0,40);
                    groove_publish();
                }
            }else if(advanced_row==ADV_CITY_SOUND && k<SOUND_EDIT){
                city_sound_row=k;
                city_sound_turn(k,delta);
            }else if(advanced_row==ADV_RADIO && !k && !radio_screen)
                mdma_radio_level=groove_adjust(mdma_radio_level,delta,0,100);
            else if(advanced_row>=ADV_MIXER && advanced_row<=ADV_DYNAMICS)
                router_turn(advanced_row,k,delta);
            panel_show();
        }
        return;
    }
    if(page==PAGE_MIX_TOOLS || page==PAGE_MIDI || page==PAGE_ADVANCED){
        if(select){
            if(page==PAGE_ADVANCED){
                unsigned row=panel_cycle(advanced_menu_index(),select,advanced_menu_count());
                advanced_selected[advanced_fx_menu]=advanced_row=advanced_menu_rows()[row];
            }
            else if(page==PAGE_MIDI){learn_armed=false;learn_target=panel_cycle(learn_target,select,8);}
            else mix_tool=panel_cycle(mix_tool,select,MIX_TOOL_COUNT);
            panel_event=0;panel_show();
        }
        fm1_enc_take(ENC_ALGORITHM);
        if(page==PAGE_MIX_TOOLS)fm1_enc_take(ENC_PRESETS);
        else panel_preset_only();
        for(unsigned k=0;k<4;k++)fm1_enc_take(ENC_KNOB1+k);
        return;
    }
    if(page==PAGE_STAGE && rec_gesture==REC_MAP){
        /* Keep the mix and city stationary while the hold is recognized. */
        int turns[]={select,fm1_enc_take(ENC_ALGORITHM),fm1_enc_take(ENC_KNOB1),
            fm1_enc_take(ENC_KNOB2),fm1_enc_take(ENC_KNOB3),fm1_enc_take(ENC_KNOB4)};
        fm1_enc_take(ENC_PRESETS);
        for(unsigned i=0;i<6;i++)if(motion_menu && turns[i]){
            unsigned param=motion_control[i];
            studio[param]=groove_adjust(studio[param],turns[i],0,studio_limit[param]);
            panel_show();
        }
        return;
    }
    if(page==PAGE_LAB && tool_menu){
        if(select){
            tool_choice=panel_cycle(tool_choice,select,LAB_COUNT);
            panel_show();
        }
        /* Discard movement during selection so it cannot edit the next tool. */
        fm1_enc_take(ENC_ALGORITHM);
        fm1_enc_take(ENC_PRESETS);
        for(unsigned k=0;k<4;k++)fm1_enc_take(ENC_KNOB1+k);
        return;
    }
    if(page==PAGE_LAB){
        if(lab_tab==LAB_SCOPE && select)scope_strip=panel_cycle(scope_strip,select,LIST_COUNT);
        lab_knobs(select);return;
    }
    if(page==PAGE_PERF){performance_knobs(select);return;}
    if(select && page==PAGE_SAVE){
        save_row=panel_cycle(save_row,select,SAVE_ROWS);
        save_kind=save_row==SAVE_POINT?RETURN_POINT_KIND:0;
        save_action=save_kind && !point_available[save_kind] && point_present[save_kind]?1:0;
        save_confirm=false;panel_notice=0;panel_show();
    }
    if (select && page != PAGE_SAVE) {
        switch (page) {
        case PAGE_HOME: case PAGE_FX: case PAGE_STAGE: case PAGE_MIX:{
            if(edit_held && (vocal_list() || sample_list())){edit_used=true;break;}
            if(edit_held || take_active || rec_gesture!=REC_IDLE || audition_buttons){
                panel_select_layer(panel_layer_turn(selected_layer,select));
                break;
            }
            panel_strip_turn(select,false);
            break;
        }
        case PAGE_GLO:
            global_confirmation = 0;
            global_row = panel_cycle(global_row, select, GLO_COUNT);
            break;
        case PAGE_SCL:
            city_tonic[active_city] = (uint8_t)panel_cycle(city_tonic[active_city], select, 12);
            groove_publish();
            break;
        case PAGE_EDIT:
            if (edit_held) {
                edit_used = true;
                editor_strip_turn(select);
            } else {
                const unsigned count = editor_post?4:panel_edit_count(selected_layer);
                if (count) edit_row = panel_cycle(edit_row, select, count);
            }
            break;
        case PAGE_SEQ:
            if (seq_layer == 0) drum_lane = panel_cycle(drum_lane, select, 6);
            else {seq_strip_turn(select);if(page!=PAGE_SEQ)return;}
            break;
        default:
            panel_select_layer(panel_layer_turn(selected_layer, select));
            break;
        }
        panel_show();
    }
    if(page==PAGE_EDIT && editor_post){
        int mode=fm1_enc_take(ENC_ALGORITHM);
        if(mode){
            if(editor_post==POST_VOCAL+1)vocal_change_mode(mode);
            else sample_choose_playback(mode);
        }
        panel_preset_only();
        for(unsigned k=0;k<4;k++){
            int d=fm1_enc_take(ENC_KNOB1+k);
            if(!d)continue;
            edit_row=k;
            if(editor_post==POST_VOCAL+1)vocal_control[k]=groove_adjust(vocal_control[k],d,0,127);
            else sample_mix_turn(k,d);
            panel_show();
        }
        return;
    }
    if(vocal_list()){
        int32_t mode=fm1_enc_take(ENC_ALGORITHM);
        if(mode){
            if(edit_held)edit_used=true;
            else if(knob_bank==BANK_LFO){lab_slot=panel_cycle(lab_slot,mode,SESSION_LFO_SLOTS);panel_show();}
            else vocal_change_mode(mode);
        }
        panel_preset_only();
        vocal_knobs(0);
        return;
    }
    if(sample_list()){
        int32_t mode=fm1_enc_take(ENC_ALGORITHM);
        if(mode){
            if(edit_held)edit_used=true;
            else if(knob_bank==BANK_LFO){lab_slot=panel_cycle(lab_slot,mode,SESSION_LFO_SLOTS);panel_show();}
            else sample_choose_playback(mode);
        }
        panel_preset_only();
        for(unsigned k=0;k<4;k++){
            int delta=fm1_enc_take(ENC_KNOB1+k);
            if(delta && session_fx_state==SESSION_FX_PENDING)session_fx_commit();
            if(delta){
                if(edit_held){edit_used=true;continue;}
                reader_knob(k);
                if(!session_effect_turn(POST_SAMPLE,k,delta))sample_mix_turn(k,delta);
                panel_show();
            }
        }
        return;
    }
    const int32_t variation = fm1_enc_take(ENC_ALGORITHM);
    const int32_t preset = fm1_enc_take(ENC_PRESETS);
    if(variation || preset)glo_tapped=fx_tapped=false;
    if(page==PAGE_SAVE && variation){
        if(save_row==SAVE_MAIN){
            if(legacy_main){
                save_current_city=save_confirm=false;
                panel_set_notice("SAVE ALL CITIES FIRST");
                return;
            }
            save_current_city^=(unsigned)variation&1u;
        }
        else if(save_row==SAVE_POINT && point_available[RETURN_POINT_KIND] && point_present[RETURN_POINT_KIND])
            save_action=panel_cycle(save_action,variation,3);
        panel_notice=0;
        save_confirm=false;panel_show();
    }
    if (page == PAGE_GLO && variation) {
        global_confirmation = 0;
        panel_adjust_global(variation);
    }
    if ((page == PAGE_GLO || page == PAGE_SAVE) && preset) {
        /* An immediate choice supersedes any pending stage change. */
        queued_city=CITY_COUNT;
        observed_city_switch=city_switch_serial;
        city_select(city_turn(active_city, preset), false);
        global_confirmation = 0;
        save_confirm = false;
        panel_show();
    }
    if (page != PAGE_GLO && page != PAGE_SAVE) {
        if (variation && page == PAGE_SCL) {
            city_major[active_city] ^= (unsigned)variation & 1u;
            groove_publish();
            panel_show();
        } else if(variation && mix_page() && knob_bank==BANK_LFO && !mix_calibration){
            lab_slot=panel_cycle(lab_slot,variation,4);panel_show();
        } else if (variation && page == PAGE_EDIT) {
            if (variation & 1) *panel_voice_edits() ^= 1u << (24u + edit_row);
            panel_show();
        } else if (variation && page != PAGE_EDIT) {
            const unsigned layer = page == PAGE_SEQ ? seq_layer : selected_layer;
            if(page==PAGE_SEQ)draft.preview=draft.ready=false;
            remember(UNDO_VARIATION,layer,0);
            uint8_t *value = &layer_variation[active_city][layer];
            *value = (uint8_t)((*value + (uint32_t)variation) & 7u);
            groove_publish();
            panel_show();
        }
        if (preset && edit_held && (page == PAGE_HOME || page == PAGE_STAGE || page == PAGE_MIX || page == PAGE_FX)) {
            edit_used = true;
            if (fm1_ms - edit_at >= 120u) {
                uint8_t *origin = &layer_origin[active_city][selected_layer];
                const unsigned next = city_turn(*origin, preset);
                if (selected_layer == 3 && next != *origin)
                    city_lead_borrowed[active_city] = city_lead_home[next];
                *origin = (uint8_t)next;
                groove_publish();
                panel_show();
            }
        } else if (preset) {
            panel_turn_city(preset);
        }
    }
    unsigned context=knob_bank<<16;
    context+=page+(selected_layer<<4)+(active_city<<8);
    if(context!=knob_context){memset(knob_sign,0,sizeof knob_sign);memset(knob_frac,0,sizeof knob_frac);memset(knob_speed,0,sizeof knob_speed);knob_context=context;}
    for(unsigned knob=0;knob<4;knob++){
        int32_t motion=fm1_enc_take(ENC_KNOB1+knob);
        if(!motion)continue;
        /* A knob edit makes the previous FX click an intentional single. */
        glo_tapped=fx_tapped=false;
        if(mix_page())reader_knob(knob);
        if (page == PAGE_SEQ) {
            if(held_seq_step<16){
                if(!seq_held_valid() || fm1_ms-held_seq_at<275u)continue;
                /* A proposed rhythm owns hit masks only. Leave the saved
                 * velocity, rules and locks alone until it is applied. */
                if(!seq_layer && draft.ready)continue;
                remember_held();
                if(seq_layer)edit_note(knob,motion);
                else{
                    unsigned s=held_seq_slot,l=held_seq_lane,t=held_seq_step;
                    if(step_bank==1)shape_full=!rule_edit(rule_key(active_city,s,l,t),knob,motion);
                    else shape_full=!shape_set(step_bank?lock_key(active_city,s,t):step_key(active_city,s,l,t),knob,motion);
                    if(!shape_full && step_bank!=2)panel_seq_activate_held();
                }
            }else if (knob == 3){
                seq_strip_turn(motion);
                if(seq_layer)draft.preview=draft.ready=false;
            }
            else if(seq_layer==0)panel_draft(knob,motion);
            else continue;
            panel_show();
        } else if(edit_held && mix_page() && !(page==PAGE_MIX && mix_calibration)){
            edit_used=true; /* Holding EDIT must not touch the resting mix. */
        } else if(mix_page() && !mix_calibration && knob_bank>=BANK_ENV){
            if(knob_bank==BANK_COLOR)
                studio[DRUM_BODY+knob]=groove_adjust(studio[DRUM_BODY+knob],motion,0,127);
            else edit_modulation(knob_bank==BANK_ENV?LAB_ENV:LAB_MATRIX,knob,motion);
            panel_show();
        } else if(sound_bank()){
            edit_row=knob;
            panel_voice_edit(knob,panel_knob_motion(knob,motion,true));
            groove_publish();
            card_updates|=1u<<knob;
        } else if (page == PAGE_HOME || page == PAGE_STAGE || page == PAGE_MIX || page == PAGE_FX) {
            uint8_t *value = knob_bank==BANK_EQ ? panel_eq[active_city][selected_layer] : knob_bank==BANK_FX ? panel_fx[active_city][selected_layer]
                                             : panel_mix[active_city][selected_layer];
            const unsigned layers=qa_ready_mask;
            const unsigned previous = value[knob];
            int32_t step=panel_knob_motion(knob,motion,false);
            value[knob] = groove_adjust(value[knob], step,0,knob_bank==BANK_EQ?15:127);
            if (knob_bank==BANK_MIX && knob == MIX_VOL) {
#if (MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB) && (defined(MDMA_TARGET) || defined(MDMA_VOLUME_HOST_TEST))
                /* Only a physical knob change in the selected leader profile.
                 * Received CC, recalls and layer publications never call TX. */
                if(ble_clock_leader && !qa_source && previous!=value[knob]){
#if MDMA_USB_LEAD_LAB
                    usb_clock_volume(selected_layer,value[knob]);
#else
                    mdma_ble_volume(selected_layer,value[knob]);
#endif
                }
#endif
                if (value[knob] == 0) panel_set_layers(qa_ready_mask & ~(1u << selected_layer));
                else if (value[knob] > previous && !all_layers_break)
                    panel_set_layers(qa_ready_mask | (1u << selected_layer));
            }
            panel_publish();
            if(layers!=qa_ready_mask || page==PAGE_STAGE || (page==PAGE_MIX && knob_bank==BANK_MIX && knob==MIX_VOL))panel_show();
            else card_updates|=1u<<knob;
        } else if (page == PAGE_EDIT && knob < panel_edit_count(selected_layer)) {
            edit_row = knob;
            edit_previous=(lead_edit_detent(*panel_voice_edits(),knob)+20)*127u/40u;
            edit_until=fm1_ms+1300;edit_layer=selected_layer;edit_parameter=knob;
            panel_voice_edit(knob,panel_knob_motion(knob,motion,true));
            groove_publish();
            panel_show();
        } else if (page == PAGE_SCL && knob < 2) {
            if (knob == 0) city_tonic[active_city] = (uint8_t)panel_cycle(city_tonic[active_city], motion, 12);
            else city_major[active_city] ^= (unsigned)motion & 1u;
            groove_publish();
            panel_show();
        }
    }
}

static void open_lab(unsigned tab,unsigned back)
{
    if((page!=PAGE_EDIT && page!=PAGE_LAB) || (tab!=LAB_ENV && tab!=LAB_MATRIX))editor_post=0;
    tool_return=back;lab_tab=tab;page=PAGE_LAB;
    tempo_cancel();stage_enabled=false;
    panel_event=0;panel_show();
}

static void open_mix_tools(unsigned row)
{
    mix_tool=row;page=PAGE_MIX_TOOLS;tempo_cancel();
    panel_event=0;panel_show();
}

static void select_mix_tool(void)
{
    if(mix_tool==MIX_TEST){
        page=PAGE_MIX;mix_calibration=true;knob_context=~0u;
        memset(knob_peak,0,sizeof knob_peak);memset(knob_total,0,sizeof knob_total);
        reset_audio_meter();
    }else if(mix_tool>=MIX_STORE_A){
        mix_snapshot((mix_tool-MIX_STORE_A)/2,(mix_tool-MIX_STORE_A)&1u);
    }else{
        if(mix_tool==MIX_STUDIO)studio_page=10; /* SPACE */
        if(mix_tool==MIX_SCOPE){
            const unsigned source=vocal_focus?LAYER_COUNT+POST_VOCAL:
                                  sample_focus?LAYER_COUNT+POST_SAMPLE:selected_layer;
            scope_strip=0;
            while(scope_strip+1<LIST_COUNT && list_layer(scope_strip)!=source)++scope_strip;
        }
        open_lab(mix_tool==MIX_LEVELS?LAB_LIVE:mix_tool==MIX_SCOPE?LAB_SCOPE:LAB_STUDIO,PAGE_MIX_TOOLS);
    }
    panel_show();
}

/* A tap toggles the compact bank. Delay solo/mute until the hold is
 * deliberate so tapping through menus never cuts a playing note. */
static bool audition_input(uint32_t b,uint32_t released)
{
    const unsigned keys=(1u<<BTN_LFO)|(1u<<BTN_ENV),previous=listen_mask;
    int open=-1;
    const bool session=sample_list() || vocal_list();
    if((!mix_page() && page!=PAGE_FX) || (page==PAGE_FX && !session) || mix_calibration || (b&~keys)){
        audition_buttons=0;
    }else{
        if((b&keys) && !audition_buttons){audition_at=fm1_ms;audition_held=false;}
        audition_buttons|=b&keys;
        if(audition_buttons && fm1_ms-audition_at>=220u)audition_held=true;
        if(!audition_held && (released&audition_buttons))
            open=(released&(1u<<BTN_LFO))?BANK_LFO:BANK_ENV;
        audition_buttons&=~released;
    }
    listen_mask=session || !audition_held?63u:(audition_buttons&(1u<<BTN_ENV))?63u^(1u<<selected_layer):
        (audition_buttons&(1u<<BTN_LFO))?1u<<selected_layer:63u;
    if(previous!=listen_mask)panel_show();
    if(open>=0){
        audition_buttons=0;listen_mask=63u;
        toggle_bank((unsigned)open);
        return true;
    }
    return false;
}

static void radio_search_close(void)
{
    radio_screen=RADIO_MAIN;
    radio_len=radio_key=radio_row=0;
    radio_text[0]=0;
    hub_search_cancel();
}

static void radio_search_buttons(uint32_t b)
{
    if(b==(1u<<BTN_OCT_DOWN)){
        if(radio_screen==RADIO_RESULTS){
            hub_search_cancel();
            radio_screen=RADIO_KEYBOARD;
        }else radio_search_close();
        return;
    }
    if(radio_screen==RADIO_RESULTS){
        if(b==(1u<<BTN_OCT_UP) && hub_search_pick(radio_row)){
            radio_screen=RADIO_MAIN;
            radio_text[0]=0;
            radio_len=0;
            radio_choice=HUB_BROWSER;
        }
        return;
    }
    if(b==(1u<<BTN_REC))radio_text[radio_len=0]=0;
    else if(b==(1u<<BTN_ENV) || (b==(1u<<BTN_OCT_UP) && radio_key==RADIO_KEY_DEL)){
        if(radio_len)radio_text[--radio_len]=0;
    }else if(b==(1u<<BTN_SEL) || (b==(1u<<BTN_OCT_UP) && radio_key==RADIO_KEY_DONE)){
        if(hub_search_start(radio_text)){
            radio_row=0;
            radio_screen=RADIO_RESULTS;
        }else panel_feedback(hub_connected()?"ENTER A STATION NAME":"CONNECT BROWSER FIRST");
    }else if(b==(1u<<BTN_OCT_UP) && radio_len<HUB_QUERY_MAX && radio_key<RADIO_KEY_DONE){
        radio_text[radio_len++]=radio_chars[radio_key];
        radio_text[radio_len]=0;
    }
}

static void panel_advanced_buttons(uint32_t b)
{
    if(!b)return;
    panel_event=0;
    if(advanced_detail && advanced_row==ADV_FACTORY){
        if(b==(1u<<BTN_SEL)){
            advanced_detail=false;
            panel_factory_user_reset();
        }else if(b==(1u<<BTN_OCT_DOWN) || b==(1u<<BTN_HOME) || b==(1u<<BTN_GLO)){
            advanced_detail=false;
            if(b==(1u<<BTN_HOME))page=PAGE_HOME;
            if(b==(1u<<BTN_GLO))page=PAGE_GLO;
        }
        panel_show();return;
    }
    if(!advanced_detail && b==(1u<<BTN_SEL)){
        panel_feedback("OCT+ OPEN   OCT- BACK");
        return;
    }
    const bool wifi=advanced_detail && advanced_row==ADV_WIFI;
    if(b&((1u<<BTN_HOME)|(1u<<BTN_GLO))){
        if(wifi)network_close();
        if((sample_editor() || sample_fx_return || (advanced_row==ADV_RADIO && radio_back==RADIO_BACK_LIST)) && b&(1u<<BTN_HOME)){
            sample_focus=true;vocal_focus=false;
        }
        if(advanced_detail && advanced_row==ADV_RADIO && radio_screen)radio_search_close();
        advanced_detail=false;advanced_fx_menu=false;sample_return_radio=sample_fx_return=false;radio_back=RADIO_BACK_MENU;
        page=b&(1u<<BTN_HOME)?PAGE_HOME:PAGE_GLO;
    }else if(advanced_detail && advanced_row==ADV_RADIO && radio_screen){
        radio_search_buttons(b);
#ifdef MDMA_NATIVE_UI_LAB
    }else if(advanced_detail && advanced_row==ADV_RADIO && b==(1u<<BTN_LFO)){
        if(!nui_toggle(&native_radio_ui,hub_active(),mdma_native_ui_running()||mdma_native_ui_retry_pending()))
#ifdef MDMA_NATIVE_ONLY_LAB
            panel_feedback("NATIVE ONLY");
#else
            panel_feedback("ENV STOP FIRST");
#endif
    }else if(advanced_detail && advanced_row==ADV_RADIO && native_radio_ui.mode && b==(1u<<BTN_SEL)){
        mdma_native_ui_retry_toggle();panel_feedback(mdma_native_ui_retry_on()?"AUTO RETRY ON":"AUTO RETRY OFF");
#endif
    }else if(advanced_detail && advanced_row==ADV_FX && sample_fx_return &&
             (b==(1u<<BTN_OCT_DOWN) || b==(1u<<BTN_FX))){
        sample_fx_return=false;
        router_extra=1;
        advanced_row=ADV_SAMPLER;
        panel_event=0;
    }else if(advanced_detail && advanced_row==ADV_FX && (b==(1u<<BTN_REC) || b==(1u<<BTN_ENV))){
        volatile uint32_t *slot=&scene_fx[active_city][fx_scene()][router_layer()];
        if(b==(1u<<BTN_ENV))*slot=0;
        else if(!*slot)*slot=0x80000000u|pack_controls((const uint8_t *)router_parameter(ADV_FX,0));
    }else if(sample_editor() && b==(1u<<BTN_FX)){
        clear_armed=false;
        if(creative_ready()){
            sample_fx_return=true;panel_event=0;
            router_extra=1;advanced_row=ADV_FX;
        }
    }else if(advanced_detail && advanced_row==ADV_RADIO && b==(1u<<BTN_REC)){
        unsigned back=radio_back;
        sample_open(SAMPLE_CAPTURE);
        radio_back=back;sample_return_radio=true;
    }else if(sample_editor() && b==(1u<<BTN_ENV)){
        if(sample_bank==SAMPLE_CAPTURE && creative_state()!=CREATIVE_CAPTURE){
            sample_capture_loop=!sample_capture_loop;
            clear_armed=false;
        }else if(creative_ready())clear_armed=true;
    }else if(sample_editor() && b==(1u<<BTN_REC)){
        if(sample_bank!=SAMPLE_CAPTURE)sample_open(SAMPLE_CAPTURE);
        else if(creative_state()!=CREATIVE_CAPTURE)sample_apply(CREATIVE_CAPTURE);
    }else if(sample_editor() && b==(1u<<BTN_SEL)){
        if(!clear_armed)sample_play();
    }else if(sample_editor() && b==(1u<<BTN_SEQ)){
        if(!creative_ready())panel_feedback("CAPTURE AUDIO FIRST");
        else sample_bank=sample_bank==SAMPLE_STEPS?SAMPLE_TRIM:SAMPLE_STEPS;
        clear_armed=false;
    }else if(sample_editor() && b==(1u<<BTN_EDIT)){
        if(creative_ready()){
            if(creative_bar())sample_bank=SAMPLE_TRIM;
            else if(sample_bank==SAMPLE_TRIM)sample_bank=SAMPLE_SOUND;
            else if(sample_bank==SAMPLE_SOUND && sample_sound_mode()==CREATIVE_LORENZ)sample_bank=SAMPLE_CHAOS;
            else sample_bank=SAMPLE_TRIM;
        }
        clear_armed=false;
    }else if(wifi && network_radio_requested(b)){
        network_close();
        advanced_selected[false]=advanced_row=ADV_RADIO;
        if(!wifi_from_radio)radio_back=RADIO_BACK_WIFI;
        wifi_from_radio=false;
#if MDMA_NETWORK
        const char *error=network_web_start();
        if(error)panel_feedback(error);
#endif
    }else if(wifi){
        if(!network_buttons(b)){
            network_close();
            if(wifi_from_radio){
                wifi_from_radio=false;
                advanced_selected[false]=advanced_row=ADV_RADIO;
            }else advanced_detail=false;
        }
    }else if(b==(1u<<BTN_OCT_DOWN)){
        if(sample_editor() && creative_state()==CREATIVE_CAPTURE){
            creative_action(CREATIVE_CANCEL);panel_show();return;
        }
        if(advanced_detail && advanced_row==ADV_SAMPLER && clear_armed){
            clear_armed=false;panel_show();return;
        }
        if(sample_editor() && sample_return_radio){
            sample_return_radio=false;
            advanced_fx_menu=false;
            advanced_selected[false]=advanced_row=ADV_RADIO;
            panel_show();return;
        }
        if(advanced_detail && advanced_row==ADV_RADIO && radio_back==RADIO_BACK_LIST){
            radio_back=RADIO_BACK_MENU;
            advanced_detail=false;page=PAGE_HOME;sample_focus=true;vocal_focus=false;
            panel_show();return;
        }
        if(advanced_detail && advanced_row==ADV_RADIO && radio_back==RADIO_BACK_WIFI){
            radio_back=RADIO_BACK_MENU;
            advanced_selected[false]=advanced_row=ADV_WIFI;
            network_enter();
            net.row=net.state==NET_CONNECTED?NET_WEB_ROW:0;
            panel_show();return;
        }
        if(!advanced_detail){
            page=advanced_fx_menu?fx_menu_return:PAGE_GLO;
            advanced_fx_menu=false;
        }
        advanced_detail=false;
    }else if(b==(1u<<BTN_OCT_UP)){
        if(!advanced_detail){
            if(advanced_row==ADV_MIDI){
                learn_armed=false;
                page=PAGE_MIDI;
            }else{
                advanced_detail=true;
                if(advanced_row==ADV_WIFI)network_enter();
                if(advanced_row==ADV_SCENES)scene_choice=flow_mode;
                if(advanced_row==ADV_SAMPLER){sample_focus=false;sample_open(SAMPLE_TRIM);}
            }
        }else if(advanced_row==ADV_CITY_SOUND && city_sound_row==SOUND_EDIT){
            panel_select_layer(selected_layer);
            detail_return=PAGE_ADVANCED;editor_post=0;
            page=PAGE_EDIT;
        }else if(advanced_row==ADV_SCENES){
            flow_mode=scene_choice;
            ++flow_restart;
        }else if(advanced_row==ADV_SAMPLER){
            if(sample_bank==SAMPLE_CAPTURE){
                if(creative_state()!=CREATIVE_CAPTURE)sample_apply(CREATIVE_CAPTURE);
            }else if(clear_armed)sample_apply(CREATIVE_CLEAR);
            else if(sample_bank==SAMPLE_STEPS)sample_toggle(sample_step);
            if(!creative_ready() && creative_state()!=CREATIVE_CAPTURE)sample_bank=SAMPLE_CAPTURE;
        }else if(advanced_row==ADV_RADIO){
#ifdef MDMA_NATIVE_UI_LAB
            if(native_radio_ui.mode){
                if(net.state!=NET_CONNECTED || !net.ip){
                    wifi_from_radio=radio_back!=RADIO_BACK_WIFI;advanced_row=ADV_WIFI;network_enter();
                }else if(!mdma_native_ui_ready())panel_feedback("LAB TRUST REQUIRED");
                else if(!mdma_native_ui_select(mdma_native_ui_choice_at(native_radio_ui.index)))
                    panel_feedback("NATIVE START FAILED");
            }else
#endif
            if(hub_active() && radio_choice==HUB_COUNT){
                if(!hub_connected())panel_feedback("CONNECT BROWSER FIRST");
                else{radio_search_close();radio_screen=RADIO_KEYBOARD;}
            }else if(hub_active())hub_command(radio_choice);
            else if(net.state!=NET_CONNECTED || !net.ip){
                wifi_from_radio=radio_back!=RADIO_BACK_WIFI;
                advanced_row=ADV_WIFI;
                network_enter();
            }else{
#if MDMA_NETWORK
                const char *error=network_web_start();
                if(error)panel_feedback(error);
#endif
            }
        }else if(advanced_row==ADV_BT){
            if(bt_role==BT_MIDI){
                if(mdma_ble_enable(1))panel_feedback("BLE UNAVAILABLE");
            }else if(bt_role==BT_HEADPHONES){
                if(!mdma_source_busy()){
                    bt_pick=0;
                    if(mdma_source_enable(1))panel_feedback("TURN OFF WI-FI AND OTHER BLUETOOTH");
                }else if(bt_pick>=bt_devices() || mdma_source_choose(bt_pick))panel_feedback("CHECK DEVICE LIST");
            }else if(!mdma_bt_enabled()){
                int state=mdma_bt_enable(1);
                if(state)panel_feedback(state==-2?"RADIO POWER CHECK FAILED":"CHECK BLUETOOTH MODE OR RADIO");
            }
            else if(!mdma_bt_connected())mdma_bt_pair(!mdma_bt_pairing());
        }
    }else if(advanced_detail && advanced_row==ADV_MONITOR && b==(1u<<BTN_ENV)){
        monitor_reset(monitor_port,fm1_ms,mdma_ble_overflows());
    }else if(advanced_detail && advanced_row==ADV_RADIO && b==(1u<<BTN_ENV)){
#if MDMA_NETWORK
#ifdef MDMA_NATIVE_UI_LAB
        if(native_radio_ui.mode)mdma_native_ui_stop();
        else
#endif
        hub_close();
#endif
    }else if(advanced_detail && advanced_row==ADV_BT && b==(1u<<BTN_ENV)){
        if(bt_role==BT_MIDI)mdma_ble_enable(0);
        else if(bt_role==BT_HEADPHONES)mdma_source_enable(0);
        else mdma_bt_enable(0);
    }
    panel_show();
}

static void panel_wireless_shortcut(unsigned row)
{
    if(page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_RADIO && radio_screen)
        radio_search_close();
    if(page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_WIFI && row!=ADV_WIFI)
        network_close();
    global_row=GLO_ADVANCED;
    advanced_open_menu(false,PAGE_GLO);
    advanced_selected[false]=advanced_row=row;
    panel_advanced_buttons(1u<<BTN_OCT_UP);
}

static void panel_fx_menu(void)
{
    if(sample_list())router_extra=1;
    if(vocal_list())router_extra=2;
    advanced_open_menu(true,page);
    tempo_cancel();panel_event=0;panel_show();
}

/* Delay the short bank switch so a double tap can open TOOLS without
 * changing MIX / FX / EQ or leaving the selected session layer. */
static bool panel_session_fx(uint32_t b,uint32_t released)
{
    const uint32_t key=1u<<BTN_FX;
    const unsigned session=vocal_list()?2:sample_list()?1:0;
    if(!session || vocal_typing || b&~key || panel_modal()){
        session_fx_state=SESSION_FX_IDLE;
        return false;
    }
    if(session_fx_state!=SESSION_FX_IDLE && session!=session_fx_layer)session_fx_state=SESSION_FX_IDLE;
    if(session_fx_state==SESSION_FX_PENDING && fm1_ms-session_fx_at>FX_DOUBLE_MS){
        session_fx_commit();
        if(!b)return true;
    }
    if(b==key){
        session_fx_state=session_fx_state==SESSION_FX_PENDING?SESSION_FX_SECOND:SESSION_FX_DOWN;
        session_fx_layer=session;
        session_fx_at=fm1_ms;
        return true;
    }
    if((released&key) && session_fx_state){
        if(session_fx_state==SESSION_FX_SECOND && fm1_ms-session_fx_at<TOOL_HOLD_MS){
            session_fx_state=SESSION_FX_IDLE;
            panel_fx_menu();
        }else{
            session_fx_state=SESSION_FX_PENDING;
            session_fx_at=fm1_ms;
        }
        return true;
    }
    return false;
}

#ifdef MDMA_TARGET
static unsigned radio_play_hold;
static uint32_t panel_radio_chord(uint32_t b,uint32_t released)
{
    const uint32_t play=1u<<BTN_PLAY,home=1u<<BTN_HOME;
    if((b&play) && hub_connected()){
        radio_play_hold=1;
        b&=~play;
    }
    if((b&home) && radio_play_hold){
        if(radio_play_hold==1){
            int result=hub_play_toggle();
            panel_feedback(result==1?"RADIO PAUSED":result==2?"RADIO RESUMED":"PLAY A RADIO SOURCE FIRST");
            radio_play_hold=2;
        }
        b&=~home;
    }
    if((released&play) && radio_play_hold){
        if(radio_play_hold==1)b|=play;
        radio_play_hold=0;
    }
    return b;
}
#endif

static void panel_cancel_live_fx(void)
{
    fx_held=fx_picker=live_ready=false;
    gesture_end();
}

static const char *session_arp_block_reason(bool sample)
{
    if(sample && creative_state()==CREATIVE_CAPTURE)return "FINISH CAPTURE FIRST";
    if(sample && !creative_ready())return "CAPTURE AUDIO FIRST";
    return 0;
}

static void panel_session_arp(bool sample)
{
    const char *blocked=session_arp_block_reason(sample);
    tempo_cancel();
    arp_return=page;arp_city=active_city;arp_keys=0;
    arp_target=sample?ARP_SAMPLE:ARP_VOCAL;
    page=PAGE_PERF;arp_session_blocked=blocked!=0;arp_on=!arp_session_blocked;perf_focus=PERF_PLAY;
    panel_event=0;
    if(blocked)panel_feedback(blocked);
    panel_show();
}

static void arp_strip_turn(int32_t delta)
{
    unsigned current=arp_target==ARP_VOCAL?LAYER_COUNT+POST_VOCAL:
        arp_target==ARP_SAMPLE?LAYER_COUNT+POST_SAMPLE:selected_layer;
    unsigned next=strip_next(current,delta);
    if(current==next)return;
    bool enabled=arp_on || arp_session_blocked;
    if(arp_target || next>=LAYER_COUNT)arp_keys=0;
    arp_session_blocked=false;
    if(next<LAYER_COUNT){
        panel_select_layer(next);
        arp_target=ARP_SYNTH;arp_on=enabled;
    }else{
        sample_focus=next==LAYER_COUNT+POST_SAMPLE;
        vocal_focus=!sample_focus;
        panel_session_arp(sample_focus);
        arp_return=PAGE_HOME;
        if(!enabled)arp_on=false;
    }
}

/* Open the focused session editor without changing its bank or playback. */
static void session_open_editor(bool voice)
{
    edit_held=false;edit_used=true;
    fx_held=fx_picker=live_ready=false;session_fx_state=SESSION_FX_IDLE;
    panel_event=0;stage_enabled=false;
    if(voice){page=PAGE_HOME;vocal_edit();}
    else sample_open(creative_ready()?SAMPLE_TRIM:SAMPLE_CAPTURE);
}

static bool session_edit_input(uint32_t b,uint32_t released)
{
    const uint32_t edit=1u<<BTN_EDIT,fx=1u<<BTN_FX;
    const unsigned focus=vocal_list()?2u:1u;
    if(b&edit){
        panel_begin_edit();
        session_edit_focus=focus;
        /* Dispose of a previous FX hold (including FX-up in this scan)
         * before consuming EDIT, or the master gesture could stay active. */
        if(fx_held){
            gesture_end();fx_held=fx_picker=live_ready=false;
            session_fx_state=SESSION_FX_IDLE;edit_used=true;
            if(released&edit)edit_held=false;
            panel_show();
            return true;
        }
    }
    if((b&fx) && (released&edit)){
        edit_held=false;session_edit_focus=0;
        return false;
    }
    if((b&fx) && edit_held && session_edit_focus==focus){
        gesture_end();session_open_editor(focus==2);return true;
    }
    if(b==edit)return true;
    if(released&edit){
        if(edit_held && !edit_used && session_edit_focus==focus &&
           fm1_ms-edit_at<250u && !panel_modal()){
            session_open_editor(focus==2);
        }
        edit_held=false;session_edit_focus=0;
        return !b;
    }
    return false;
}

static bool panel_buttons(uint32_t b, uint32_t released)
{
    if(preview_kit() && (qa_save_pending || queued_city<CITY_COUNT || page!=PAGE_SEQ))
        draft.preview=false;
    if(take_active && !take_matches()){
        take_active=false;panel_feedback("TAKE CANCELED");
        if(page==PAGE_HOME)b&=~((1u<<BTN_SEL)|(1u<<BTN_REC)|(1u<<BTN_OCT_UP)|(1u<<BTN_OCT_DOWN));
    }
    const uint32_t edit_key=1u<<BTN_EDIT,fx_key=1u<<BTN_FX,glo_key=1u<<BTN_GLO;
    if(tempo_direction && (b&~((1u<<BTN_OCT_DOWN)|(1u<<BTN_OCT_UP))))tempo_cancel();
    if((b&~fx_key) || panel_modal()){
        fx_tapped=false;
        session_fx_state=SESSION_FX_IDLE;
    }
    if((b&~glo_key) || panel_modal() || (page!=PAGE_GLO && page!=PAGE_HOME) ||
       (!glo_held && fm1_ms-glo_release_at>GLO_DOUBLE_MS))glo_tapped=false;
    /* GLO is resolved on release. Holding help never enters Global or
     * edits the underlying bank, even when a knob is turned. */
    if(b&glo_key){
        tempo_cancel();
        drum_solo=false;
        session_seq_hold=false;glo_at=fm1_ms;glo_held=true;glo_shortcut_used=false;
        /* A sounding FX belongs to the held key, not to the overlay.
         * A pending tap or bank picker must never commit under Help. */
        if(!fx_held || !gesture_active)panel_cancel_live_fx();
        edit_held=false;
        // Do not turn a pending tap into a bank change under Help.
        if(!audition_held)audition_buttons=0;
        rec_gesture=REC_IDLE;motion_menu=tool_menu=false;seq_held=false;
        panel_show();
    }
    if(glo_held){
        /* Help owns new inputs, not the release of sounding gestures.
         * Handle FX-up even when GLO-up arrived in the same scan. */
        if(fx_held && (released&fx_key)){panel_cancel_live_fx();panel_show();}
        if(audition_buttons)audition_input(0,released);
        if(!glo_shortcut_used && !(released&glo_key)){
            const uint32_t chord=b&~glo_key;
            const unsigned row=chord==(1u<<BTN_HOME)?ADV_RADIO:
                               chord==fx_key?ADV_WIFI:
                               chord==(1u<<BTN_SEL)?ADV_BT:ADV_COUNT;
            if(row!=ADV_COUNT){
                glo_tapped=false;
                glo_shortcut_used=true;
                if(!panel_modal() && !vocal_typing){
                    panel_cancel_live_fx();
                    if(audition_buttons)audition_input(glo_key,0);
                    learn_armed=false;panel_wireless_shortcut(row);
                }else panel_show();
            }
        }
        if(!(released&glo_key))return false;
        glo_held=false;panel_show();
        if(glo_shortcut_used){glo_shortcut_used=false;return false;}
        if(fm1_ms-glo_at>=HELP_HOLD_MS){glo_tapped=false;return false;}
        panel_cancel_live_fx();
        if(audition_buttons)audition_input(glo_key,0);
        if(glo_tapped){
            glo_tapped=false;
            global_row=GLO_ADVANCED;
            panel_global_press(1);
            return false;
        }
        b=glo_key;
    }
    /* PLAY is transport, independent from list focus and editor. SEL is
     * the local audition/mute. The GLO overlay and radio chord own their
     * keys before transport is dispatched. */
    if(b&(1u<<BTN_PLAY)){
        panel_cancel_live_fx();
        if(edit_held)edit_used=true;
        if(released&edit_key)edit_held=false;
        if(rec_gesture){rec_gesture=REC_IDLE;motion_menu=tool_menu=false;}
        if(released&audition_buttons){
            audition_buttons=0;audition_held=false;listen_mask=63;
        }
        const unsigned pair=GROOVE_DRUMS|GROOVE_BASS, layers=panel_recall_layers();
        panel_edit_live_layers(layers&pair ? layers&~pair : layers|pair);
        panel_show();
        /* Do not manufacture an isolated confirmation from a chord. */
        return false;
    }
    if(page==PAGE_LAB && lab_tab==LAB_SYSTEM && b==(1u<<BTN_OCT_DOWN)){
        tempo_cancel();page=PAGE_GLO;global_row=GLO_SYSTEM;system_details=false;panel_show();return false;
    }
    if(seq_browse && (page==PAGE_VOCAL_SEQ || sample_editor())){
        if(b==(1u<<BTN_OCT_DOWN) || b==(1u<<BTN_OCT_UP)){
            seq_strip_turn(b==(1u<<BTN_OCT_DOWN)?-1:1);return false;
        }
        if(b==(1u<<BTN_SEL)){
            seq_browse=false;panel_event=0;panel_show();return false;
        }
        if(b==(1u<<BTN_SEQ)){
            session_seq_hold=true;session_seq_moved=false;return false;
        }
        if(b==(1u<<BTN_HOME) || (session_seq_hold && !session_seq_moved && (released&(1u<<BTN_SEQ)))){
            seq_browse=session_seq_hold=seq_held=seq_fill_gesture=false;
            advanced_detail=advanced_fx_menu=false;
            page=PAGE_HOME;stage_enabled=false;panel_event=0;panel_show();return false;
        }
        if(b)seq_browse=false;
    }
    /* In step editors a tap keeps its original action. A held SEQ
     * reserves SELECT for changing strips instead of editing a step. */
    if(b)session_seq_hold=false;
    if(session_seq_hold && (released&(1u<<BTN_SEQ))){
        session_seq_hold=false;
        if(!session_seq_moved && !b){
            if(page==PAGE_VOCAL_SEQ){page=PAGE_HOME;vocal_focus=true;panel_show();}
            else if(sample_editor())panel_advanced_buttons(1u<<BTN_SEQ);
        }
        if(!b)return false;
    }
    if(b==(1u<<BTN_SEQ) && (page==PAGE_VOCAL_SEQ || (sample_editor() &&
       (sample_bank==SAMPLE_STEPS || (!creative_ready() && creative_state()!=CREATIVE_CAPTURE))))){
        session_seq_hold=true;session_seq_moved=false;return false;
    }
    if(page==PAGE_ADVANCED){
        if(sample_editor() && b==(1u<<BTN_ARP)){panel_session_arp(true);return false;}
        panel_advanced_buttons(b);
        return false;
    }
    if(vocal_typing){vocal_input(b);return false;}
    if(page==PAGE_VOCAL_SEQ){
        if(b&glo_key){page=PAGE_GLO;vocal_focus=false;panel_show();}
        else if(b&((1u<<BTN_HOME)|(1u<<BTN_SEQ)|(1u<<BTN_OCT_DOWN))){
            page=PAGE_HOME;vocal_focus=true;panel_show();
        }else if(b==(1u<<BTN_OCT_UP))vocal_seq_hit(vocal_step);
        else if(b==(1u<<BTN_ARP))panel_session_arp(false);
        else if(b==edit_key){page=PAGE_HOME;vocal_focus=true;vocal_edit();}
        else if(b==(1u<<BTN_SEL)){
            vocal_toggle();
            panel_show();
        }
        return false;
    }
    const bool session_layer=sample_list() || vocal_list();
    const uint32_t contour_keys=(1u<<BTN_ENV)|(1u<<BTN_LFO);
    if(session_layer && session_edit_input(b,released))return false;
    if(session_layer && edit_held && (b==(1u<<BTN_ENV) || b==(1u<<BTN_LFO))){
        edit_used=true;edit_held=false;session_edit_focus=0;
        open_lab(b==(1u<<BTN_ENV)?LAB_ENV:LAB_MATRIX,page);
        editor_post=1+(vocal_focus?POST_VOCAL:POST_SAMPLE);
        return false;
    }
    if(session_layer && (b&contour_keys) && !(b&~contour_keys)){
        if(edit_held)edit_used=true;
        gesture_end();fx_held=fx_picker=live_ready=false;
        audition_input(b,released);
        return false;
    }
    if(b==fx_key)panel_begin_fx();
    if(fx_held && (b&~fx_key)){
        gesture_end();fx_held=fx_picker=live_ready=false;panel_show();
    }
    if(fx_held){
        const bool long_press=fx_used || fm1_ms-fx_at>=LIVE_FX_HOLD_MS;
        if(released&fx_key){
            fx_held=false;
            if(fx_picker){
                session_fx_state=SESSION_FX_IDLE;
                fx_tapped=false;
                if(fx_choice==BANK_COUNT){studio_page=9;open_lab(LAB_STUDIO,page);}
                else select_bank(fx_choice);
            }else if(long_press){
                session_fx_state=SESSION_FX_IDLE;
                fx_tapped=false;gesture_end();
                live_ready=false;panel_show();
            }else if(session_layer){
                panel_session_fx(b,released);
            }else if(fx_tapped && fx_at-fx_tap_at<=FX_DOUBLE_MS &&
                     page==fx_first_page && knob_bank==fx_next_bank){
                bank_return[fx_next_bank]=fx_next_return;
                knob_bank=fx_first_bank;knob_context=~0u;fx_tapped=false;
                panel_fx_menu();
            }else{
                fx_tapped=true;fx_tap_at=fm1_ms;fx_first_page=page;fx_first_bank=knob_bank;
                fx_next_bank=knob_bank<=BANK_EQ?(knob_bank+1)%3:BANK_FX;
                fx_next_return=bank_return[fx_next_bank];
                select_bank(fx_next_bank);
            }
            fx_picker=false;
        }else if(long_press && !fx_picker){
            if(!live_ready){live_ready=true;panel_show();}
            session_fx_state=SESSION_FX_IDLE;
        }else if(session_layer && !fx_picker)panel_session_fx(b,released);
        return false;
    }
    if(panel_session_fx(b,released))return false;
    const bool from_mix_lab=page==PAGE_LAB && tool_return==PAGE_MIX_TOOLS;
    if(b==(1u<<BTN_OCT_DOWN) && (from_mix_lab || (page==PAGE_MIX && mix_calibration))){
        mix_calibration=false;knob_context=~0u;tool_menu=false;
        open_mix_tools(mix_tool);
        return false;
    }
    /* Preserve focus across HOME. MAP and MIXER own their SEL/REC shortcuts. */
    const bool view_key=b==(1u<<BTN_HOME) || b==(1u<<BTN_OCT_UP) || b==(1u<<BTN_OCT_DOWN) ||
        ((page==PAGE_STAGE || page==PAGE_MIX) && (b==(1u<<BTN_SEL) || b==(1u<<BTN_REC)));
    if(!(page==PAGE_PERF && arp_target==ARP_VOCAL) && !vocal_list() && page!=PAGE_MIX_TOOLS && !from_mix_lab && !mix_calibration)vocal_focus=false;
    if(vocal_list() && b && !view_key){
        if(b==(1u<<BTN_ARP)){panel_session_arp(false);return false;}
        if(b==(1u<<BTN_REC)){session_open_editor(true);return false;}
        if(b==(1u<<BTN_SEQ)){
            stage_enabled=false;page=PAGE_VOCAL_SEQ;vocal_step=0;panel_event=0;panel_show();return false;
        }
        if(b==(1u<<BTN_SEL)){
            vocal_toggle();
            panel_show();return false;
        }
        router_extra=2;vocal_focus=false;panel_show();
    }
    if(!(page==PAGE_PERF && arp_target==ARP_SAMPLE) && !sample_list() && page!=PAGE_MIX_TOOLS && !from_mix_lab && !mix_calibration)sample_focus=false;
    if(sample_list() && b && !view_key){
        if(b==(1u<<BTN_ARP)){panel_session_arp(true);return false;}
        if(!creative_ready()){
            bool recording=creative_state()==CREATIVE_CAPTURE;
            if(!recording && b==(1u<<BTN_SEL)){
                panel_wireless_shortcut(ADV_RADIO);
                radio_back=RADIO_BACK_LIST;
                return false;
            }
            if(b==(1u<<BTN_SEQ)){
                panel_feedback(recording?"EDIT RETURNS TO CAPTURE":"REC OPENS CAPTURE");
                return false;
            }
            if(recording && (b==(1u<<BTN_SEL) || b==(1u<<BTN_REC))){
                stage_enabled=false;
                sample_open(SAMPLE_CAPTURE);
                return false;
            }
        }
        if(b==(1u<<BTN_SEL)){
            sample_play();
            panel_show();return false;
        }
        if(b==(1u<<BTN_REC) || b==(1u<<BTN_SEQ)){
            stage_enabled=false;
            sample_open(b==(1u<<BTN_REC)?SAMPLE_CAPTURE:SAMPLE_STEPS);
            return false;
        }
        router_extra=1;sample_focus=false;panel_show();
    }
    if(b&edit_key)panel_begin_edit();
    if(edit_held && mix_page() && !mix_calibration &&
       (b&(fx_key|(1u<<BTN_ENV)|(1u<<BTN_LFO)))){
        gesture_end();live_ready=false;edit_used=true;
        if(released&edit_key)edit_held=false;
        if(b&fx_key){detail_return=page;editor_post=0;page=PAGE_EDIT;panel_show();}
        else open_lab((b&(1u<<BTN_ENV))?LAB_ENV:LAB_MATRIX,page);
        return false;
    }
    if(page!=PAGE_MIDI)learn_armed=false;
    if(page!=PAGE_MIX)mix_calibration=false;
    const uint32_t end_gesture=(1u<<BTN_LFO)|(1u<<BTN_ENV)|(1u<<BTN_HOME)|(1u<<BTN_GLO)|(1u<<BTN_ARP)|
        (1u<<BTN_SEQ)|(1u<<BTN_SAVE)|(1u<<BTN_SEL)|(1u<<BTN_PLAY)|(1u<<BTN_REC);
    if(b&end_gesture){
        gesture_end();
        if(live_ready){live_ready=false;panel_show();}
        if(edit_held && (b&end_gesture))edit_used=true;
    }
    /* SAVE and ARP can return before the regular EDIT release handler. */
    if(gesture_cancelled && (released&(1u<<BTN_EDIT)))edit_held=false;
    /* A hold belongs to the page where it started. Other buttons cancel it. */
    const uint32_t rec=1u<<BTN_REC;
    if(rec_gesture && ((b&~rec) || page!=(rec_gesture==REC_TAKE?PAGE_HOME:rec_gesture==REC_MAP?PAGE_STAGE:PAGE_LAB))){
        rec_gesture=REC_IDLE;
        motion_menu=tool_menu=false;
        panel_show();
    }
    if(audition_input(b,released))return false;
    if(page==PAGE_HOME && take_active){
        if(b==(1u<<BTN_OCT_UP)){take_finish();return false;}
        if(b==(1u<<BTN_OCT_DOWN)){take_toggle();return false;}
        if(b&(1u<<BTN_SEL))return false;
    }
    if(page==PAGE_MIX_TOOLS){
        if(b&(rec|(1u<<BTN_OCT_DOWN))){page=PAGE_MIX;panel_show();return false;}
        if(b==(1u<<BTN_OCT_UP)){select_mix_tool();return false;}
        if(b&(1u<<BTN_SEL))return false;
    }
    if(page==PAGE_MIDI){
        if(b==(1u<<BTN_OCT_DOWN)){
            if(!learn_armed)page=global_row==GLO_ADVANCED?PAGE_ADVANCED:PAGE_GLO;
            learn_armed=false;panel_event=0;panel_show();return false;
        }
        if(b==(1u<<BTN_OCT_UP)){learn_armed=true;panel_event=0;panel_show();return false;}
        if(b&(1u<<BTN_SEL))return false;
        if(b&(1u<<BTN_ENV)){
            if(learned_cc[learn_target])panel_feedback("MIDI MAPPING CLEARED");
            learned_cc[learn_target]=0;learn_armed=false;panel_show();return false;
        }
        if(b)learn_armed=false;
    }
    if(page==PAGE_SCL && (b&rec)){open_lab(LAB_TUNE,PAGE_SCL);return false;}
    if(page==PAGE_EDIT && (b&rec)){open_lab(LAB_MATRIX,PAGE_EDIT);return false;}
    if(page==PAGE_EDIT && (b&(1u<<BTN_SEL))){
        open_lab(LAB_ENV,PAGE_EDIT);return false;
    }
    if(page==PAGE_SEQ && !seq_layer && (seq_held || (b&(1u<<BTN_SEQ))) && (b&(1u<<BTN_SEL))){
        seq_held=false;seq_fired=true;
        if(held_seq_step==16){
            if(draft.ready){panel_feedback("KEEP OR CANCEL NEW RHYTHM");return false;}
            lab_scene=panel_scene();open_lab(LAB_GROUPS,PAGE_SEQ);
        }
        return false;
    }
    if(page==PAGE_LAB && (lab_tab==LAB_ENV || lab_tab==LAB_MATRIX) && editor_post && !tool_menu &&
       (b==(1u<<BTN_SEL) || b==(1u<<(lab_tab==LAB_ENV?BTN_ENV:BTN_LFO)))){
        page=tool_return;
        if(page==PAGE_EDIT){panel_show();return false;}
        if(mix_page()){
            vocal_focus=editor_post==POST_VOCAL+1;
            sample_focus=editor_post==POST_SAMPLE+1;
        }
        editor_post=0;panel_show();return false;
    }
    if(page==PAGE_LAB && lab_tab!=LAB_SYSTEM && !tool_menu && (b&(1u<<BTN_SEL))){
        if(lab_tab==LAB_ENV && !editor_post)envelope_link();
        else {page=from_mix_lab?PAGE_MIX:tool_return;panel_show();}
        return false;
    }
    if((page==PAGE_EDIT || (page==PAGE_LAB && lab_tab!=LAB_SYSTEM)) &&
        (b&((1u<<BTN_LFO)|(1u<<BTN_ENV)))){
        unsigned tab=b&(1u<<BTN_LFO)?LAB_MATRIX:LAB_ENV;
        if(page==PAGE_LAB && lab_tab==tab){page=tool_return;panel_show();}
        else open_lab(tab,page==PAGE_EDIT?PAGE_EDIT:tool_return);
        return false;
    }
    if(b==rec && !edit_held && (page==PAGE_HOME || page==PAGE_STAGE || (page==PAGE_LAB && lab_tab!=LAB_SYSTEM))){
        rec_at=fm1_ms;
        rec_gesture=page==PAGE_HOME?REC_TAKE:page==PAGE_STAGE?REC_MAP:REC_TOOL;
    }
    if(rec_gesture==REC_TOOL && !tool_menu && fm1_ms-rec_at>=TOOL_HOLD_MS){
        tool_choice=lab_tab;
        tool_menu=true;
        panel_show();
    }
    if(rec_gesture==REC_MAP && !motion_menu && fm1_ms-rec_at>=TOOL_HOLD_MS){
        motion_menu=true;
        panel_show();
    }
    if(released&rec){
        if(rec_gesture==REC_TAKE && fm1_ms-rec_at<TOOL_HOLD_MS)take_toggle();
        if(rec_gesture==REC_MAP){
            if(!motion_menu){
                tempo_cancel();
                tool_return=PAGE_STAGE;lab_tab=LAB_SCOPE;
                page=PAGE_LAB;
                stage_enabled=false;
            }
            motion_menu=false;
            panel_show();
        }
        if(rec_gesture==REC_TOOL){
            panel_event=0;editor_post=0;lab_tab=tool_menu?tool_choice:(lab_tab+1u)%LAB_COUNT;
            tool_menu=false;
            panel_show();
        }
        rec_gesture=REC_IDLE;
    }
    if(page==PAGE_SEQ && held_seq_step==16 && (b&(rec|(1u<<BTN_SEL)))){
        if(draft.ready)panel_feedback("KEEP OR CANCEL NEW RHYTHM");
        else if(b&rec){if(history_at)undo_apply();else panel_feedback("NOTHING TO UNDO");}
        else if(history_at<history_len)history_apply(true);
        else panel_feedback("NOTHING TO REDO");
        return false;
    }
    if(b&(1u<<BTN_ARP)){
        tempo_cancel();
        if(page==PAGE_PERF && arp_target){
            page=arp_return;arp_target=ARP_SYNTH;arp_on=false;arp_keys=0;
            panel_event=0;panel_show();return false;
        }
        arp_target=ARP_SYNTH;arp_session_blocked=false;
        arp_on = page != PAGE_PERF;
        page = arp_on ? PAGE_PERF : PAGE_HOME;
        perf_focus=PERF_PLAY;panel_event=0;panel_show();return false;
    }
    if(page==PAGE_PERF){
        if(b&(1u<<BTN_REC)){
            learn_armed=false;
            perf_focus=PERF_PLAY;
            if(!(groove_enabled&GROOVE_DRUMS))panel_feedback("START DRUMS FOR A FILL");
            else if(fill_active)panel_feedback("DRUM FILL PLAYING");
            else if(fill_queued){fill_queued=false;panel_feedback("DRUM FILL CANCELED");}
            else{fill_queued=true;panel_event=0;panel_show();}
            return false;
        }
        if(b&(1u<<BTN_SEL)){
            if(arp_target && arp_session_blocked){
                const char *blocked=session_arp_block_reason(arp_target==ARP_SAMPLE);
                if(blocked){panel_feedback(blocked);return false;}
                arp_session_blocked=false;
            }
            arp_on=!arp_on;perf_focus=PERF_PLAY;
            panel_event=0;panel_show();return false;
        }
    }
    if(page==PAGE_SEQ && (b&(1u<<BTN_REC)) && seq_held_valid() && fm1_ms-held_seq_at>=275u){
        if(!seq_layer && draft.ready)return false;
        unsigned s=held_seq_slot,l=held_seq_lane,t=held_seq_step;
        remember_held();
        if(seq_layer)melody_write(active_city,seq_layer,held_seq_variation,t,STEP_AUTO);
        else{
            unsigned id=step_bank==1?rule_key(active_city,s,l,t):step_bank?lock_key(active_city,s,t):step_key(active_city,s,l,t);
            int idx=shape_index(id);
            if(idx>=0)step_shapes[idx]=(StepShape){0};
        }
        shape_full=false;panel_show();
    }
    if(page==PAGE_SEQ && !seq_layer && (b&(1u<<BTN_ENV))){step_bank=(step_bank+1)%3;panel_show();}
    if(released&(1u<<BTN_LFO) || page!=PAGE_SEQ)drum_solo=false;
    if(page==PAGE_SEQ && !seq_layer && (b&(1u<<BTN_LFO)))drum_solo=true;
    if(safe_boot && (b&(1u<<BTN_SAVE))){
        page=PAGE_LAB;lab_tab=LAB_SYSTEM;panel_show();return false;
    }
    if (b & (1u << BTN_SAVE)) {
        page = page == PAGE_SAVE ? PAGE_HOME : PAGE_SAVE;
        save_row=save_kind=save_action=0;
        save_current_city=false;
        save_confirm = false;
        tempo_cancel();
        panel_show();
        return false;
    }
    if(page==PAGE_MIX && (b&(rec|(1u<<BTN_SEL)))){
        if(mix_calibration){mix_calibration=false;knob_context=~0u;panel_show();}
        else open_mix_tools(b&rec?MIX_STORE_A:MIX_LEVELS);
        return false;
    }
    if (b & (1u << BTN_HOME)) {
        page = page==PAGE_HOME?PAGE_STAGE:page==PAGE_STAGE?PAGE_MIX:PAGE_HOME;
        mix_calibration=false;
        stage_enabled = page == PAGE_STAGE;
        map_static=false;
        panel_show();
    }
    if(b&fx_key){
        if(page==PAGE_EDIT){page=PAGE_MIX;select_bank(BANK_MIX);}
        else {page=PAGE_HOME;stage_enabled=false;select_bank(BANK_FX);}
        mix_calibration=false;panel_show();
    }
    if(released&edit_key){
        if(edit_held && !edit_used && !panel_modal() && fm1_ms-edit_at<(mix_page()?250u:500u)){
            if(mix_page() && !mix_calibration)toggle_bank(BANK_SOUND);
            else if(page==PAGE_EDIT){
                page=detail_return;
                if(editor_post && mix_page()){vocal_focus=editor_post==POST_VOCAL+1;sample_focus=!vocal_focus;}
                editor_post=0;
            }
            else {detail_return=PAGE_HOME;editor_post=0;page=PAGE_EDIT;}
            panel_show();
        }
        edit_held=false;
    }
    if (b & (1u << BTN_SEQ)) {
        seq_held = true;
        seq_fill_gesture = mix_page();
        seq_fired = false;
        seq_at = fm1_ms;
        if(page==PAGE_SEQ)panel_show();
    }
    const uint32_t octave=b&((1u<<BTN_OCT_DOWN)|(1u<<BTN_OCT_UP));
    if(page==PAGE_SEQ && seq_held && !seq_fill_gesture && octave){
        /* Consume the chord even if the transfer is refused. Releasing
         * SEQ must not exit the editor or discard a draft. */
        seq_fired=true;
        if(released&(1u<<BTN_SEQ))seq_held=false;
        if(held_seq_step<16)return false;
        shape_full=false;
        if(seq_layer==4)panel_feedback("DRONE HAS NO PATTERN");
        else if(octave==(1u<<BTN_OCT_DOWN))seq_copy();
        else if(octave==(1u<<BTN_OCT_UP))seq_paste();
        else panel_feedback("PRESS ONLY OCT- OR OCT+");
        return false;
    }
    if (seq_held && seq_fill_gesture && !seq_fired &&
        mix_page() && fm1_ms - seq_at >= 350u) {
        if ((groove_enabled & GROOVE_DRUMS) && !fill_active) fill_queued = !fill_queued;
        seq_fired = true;
    }
    if (released & (1u << BTN_SEQ)) {
        if (seq_held && !seq_fired) {
            page = page == PAGE_SEQ ? PAGE_HOME : PAGE_SEQ;
            if(page!=PAGE_SEQ)draft.ready=draft.preview=false;
            panel_show();
        }
        seq_held = false;
    }
    if (b & (1u << BTN_GLO)) {
        glo_tapped=!panel_modal();
        page = page == PAGE_GLO ? PAGE_HOME : PAGE_GLO;
        glo_release_at=fm1_ms;
        global_confirmation = 0;
        panel_show();
    }
    const int direction = b & (1u << BTN_OCT_UP) ? 1 :
                          b & (1u << BTN_OCT_DOWN) ? -1 : 0;
    if (page == PAGE_SAVE) {
        if (direction < 0) {
            save_confirm = false;
        } else if (direction > 0) {
            if(mdma_store_pending(&groove_store)){
                save_confirm=false;
                panel_set_notice("AUTOSAVE BUSY. STOP PLAYBACK");
                panel_show();
                return false;
            }
            if(!save_kind && !groove_save_ready){
                save_confirm=false;
                panel_set_notice("MAIN SAVE PROTECTED");
                panel_show();
                return false;
            }
            if(save_kind && save_action && !point_present[save_kind]){
                panel_set_notice("NO CITY BACKUP");return false;
            }
            if (save_kind && !point_available[save_kind] && !(point_present[save_kind] && save_action==1)) {
                panel_set_notice(point_block_reason[save_kind] ? point_block_reason[save_kind] : "FLASH OFFLINE");
                return false;
            }
            if (save_confirm) {
                save_confirm = false;
                if(save_radio_streaming()){panel_set_notice("PAUSE RADIO BEFORE SAVE");return false;}
                if(creative_state()==CREATIVE_CAPTURE){panel_set_notice("FINISH SAMPLE CAPTURE FIRST");return false;}
                panel_show();
                return true;
            }
            save_confirm = true;
        }
        if (direction) panel_show();
        return false;
    }
    if (b & (1u << BTN_SEL)) {
        if(page==PAGE_LAB && lab_tab==LAB_SYSTEM){
            reset_audio_meter();
            system_details=false;
            panel_show();
            return false;
        }
        if(page==PAGE_GLO){
            return false;
        }
        if(page==PAGE_SEQ)return false;
        if(page==PAGE_STAGE)map_static=!map_static;
        else page = page == PAGE_SCL ? PAGE_HOME : PAGE_SCL;
        panel_show();
    }
    if (b & (1u << BTN_SEL))
        panel_show();
    GrooveEdit *edit = &groove_edits[active_city];
    /* Keep the active editor and slot. SEQ has its own layer cursor. */
    if(page==PAGE_MIDI){tempo_cancel();return false;}
    if (page == PAGE_EDIT || page == PAGE_LAB || page == PAGE_SEQ || page == PAGE_PERF || sound_bank()) {
        tempo_cancel();
        if (!direction) return false;
        if(sound_bank())panel_strip_turn(direction,true);
        else if (page == PAGE_SEQ) {
            if (held_seq_step < 16) return false;
            draft.preview=draft.ready=false;
            seq_strip_turn(direction);
        } else {
            if (page == PAGE_LAB && !lab_uses_layer()) return false;
            if (page == PAGE_PERF) {
                learn_armed=false;perf_focus=PERF_PLAY;panel_event=0;
            }
            if(page==PAGE_EDIT || (page==PAGE_LAB && (lab_tab==LAB_ENV || lab_tab==LAB_MATRIX)))editor_strip_turn(direction);
            else if(page==PAGE_PERF)arp_strip_turn(direction);
            else panel_select_layer(panel_layer_turn(selected_layer, direction));
        }
        panel_show();
        return false;
    }
    if (page != PAGE_GLO) {
        if (direction && !tempo_direction) {
            tempo_direction = direction;
            tempo_start = edit->bpm;
            tempo_at = fm1_ms;
        }
        if (tempo_direction) {
            const uint32_t elapsed = fm1_ms - tempo_at;
            const unsigned button = tempo_direction > 0 ? BTN_OCT_UP : BTN_OCT_DOWN;
            int bpm = edit->bpm;
            if (released & (1u << button)) {
                bpm = elapsed < 250u ? tempo_start + tempo_direction :
                      tempo_manual[active_city] ? bpm : tempo_start;
                tempo_direction=0;
            } else if (elapsed >= 250u) {
                const int progress = elapsed >= 3250u ? 3000 : (int)elapsed - 250;
                const int end = tempo_direction > 0 ? 240 : 60;
                bpm = tempo_start + (end - tempo_start) * progress / 3000;
            }
            bpm = groove_adjust(0, bpm, 60, 240);
            if (edit->bpm != bpm) {
                edit->bpm = (uint8_t)bpm;
                groove_publish();
                panel_show();
            }
        }
        return false;
    }
    tempo_cancel();
    if (!direction) return false;
    panel_global_press(direction);
    return false;
}
