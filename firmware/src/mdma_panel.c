/* SPDX-License-Identifier: GPL-3.0-only */
enum { PAGE_HOME, PAGE_FX, PAGE_EDIT, PAGE_SEQ, PAGE_GLO, PAGE_SAVE, PAGE_SCL, PAGE_STAGE, PAGE_MIX, PAGE_PERF, PAGE_LAB };
enum { LAB_MATRIX, LAB_ENV, LAB_TUNE, LAB_GROUPS, LAB_SCOPE, LAB_COUNT, LAB_SYSTEM=LAB_COUNT };
static unsigned lab_tab,lab_slot,lab_pitch,lab_scene;
enum { REC_IDLE, REC_SKIN, REC_TOOL };
enum { SKIN_HOLD_MS=600, TOOL_HOLD_MS=350 };
static unsigned rec_gesture,tool_choice;
static bool tool_menu;
static uint32_t rec_at;
static unsigned page, selected_layer = 1;
static const char *const layer_label[6]={"DRUMS","BASS","PLUCK","LEAD","AMB","SPARKS"};

static const char *const mix_label[] = {"VOL", "PAN", "FLT", "RES"};
enum { BANK_MIX, BANK_FX, BANK_EQ };
static unsigned knob_bank;
static bool mix_page(void){return page==PAGE_HOME || page==PAGE_STAGE || page==PAGE_MIX;}
static const char *const fx_label[] = {"REV", "DLY", "PHS", "SAT"};
static bool panel_dirty = true, save_confirm,mix_calibration;
static unsigned audition_buttons;
static uint32_t knob_previous_ms[4];
static int knob_sign[4];
static unsigned knob_peak[4],knob_total[4];
/* Encoder feel: the knob behaves like a wheel. Slow turns move one step per click. Only a sustained fast spin adds gain, and the gain follows a smoothed speed in clicks
 * per second, so it rises and falls gradually. There is no inertia after the knob is released. */
enum { KNOB_BASE_Q8 = 256, KNOB_MAX_Q8 = 5 * 256, KNOB_FAST_START = 36, KNOB_FAST_FULL = 135 };
static unsigned knob_speed[4];
static int32_t knob_frac[4];
static unsigned knob_context=~0u;
enum { GLO_RELEASE, GLO_CLOCK, GLO_SWING, GLO_BASS, GLO_LEAD, GLO_SKIN, GLO_PALETTE, GLO_SYSTEM, GLO_CREATE, GLO_DELETE, GLO_RESET, GLO_COUNT };
enum { GLO_DIALOG_NONE, GLO_DIALOG_LIMIT, GLO_DIALOG_FACTORY };
static unsigned global_confirmation;
static bool reset_all_cities;
static unsigned held_seq_step=16,held_seq_key,held_seq_lane,held_seq_slot,held_seq_city;
static bool shape_full,drum_solo;
static unsigned held_seq_layer,held_seq_variation,step_bank;
static bool prisma=true;
static unsigned edit_previous,edit_parameter,edit_layer;
static uint32_t edit_until;
static uint32_t held_seq_at;
static unsigned global_row, seq_layer, drum_lane, edit_row;
static bool edit_held, edit_used, help_visible;
static uint32_t edit_at, seq_at, observed_city_switch;
static bool seq_held, seq_fill_gesture, seq_fired;
static int tempo_direction, tempo_start;
static uint32_t tempo_at;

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
        city_select(playing_city == queued_city ? playing_city : queued_city, true);
        queued_city = CITY_COUNT;
        panel_dirty = true;
    }
}

static unsigned before_break = GROOVE_ALL;
static bool all_layers_break;

static void panel_set_layers(unsigned mask)
{
    for (unsigned layer = 0; layer < LAYER_COUNT; ++layer)
        if (!panel_mix[active_city][layer][MIX_VOL]) mask &= ~(1u << layer);
    qa_ready_mask = mask;
    if (mask) mix_break=all_layers_break=false;
    groove_enabled = !qa_source || qa_running ? mask : 0;
}

static void panel_all_layers(void)
{
    if (qa_ready_mask) {
        before_break = qa_ready_mask;
        panel_set_layers(0);
        mix_break=all_layers_break=true;
    } else {
        panel_set_layers(before_break);
        all_layers_break = false;
        before_break = GROOVE_ALL;
    }
}

static void panel_show(void)
{
    panel_dirty = true;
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
    event_until=fm1_ms+1050u;
    panel_show();
}

#include "mdma_lab.c"
#include "mdma_performance.c"
#include "mdma_lcd.c"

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
    if (layer != selected_layer) edit_row = 0;
    selected_layer = layer;
}

/* The reference maps the eleven raised keys, left to right, to four
 * scenes, six layers and ALL LAYERS. Internal layer indices follow MIDI. */
static int panel_key(unsigned key)
{
    static const uint8_t raised[] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
    for (unsigned i = 0; i < sizeof raised; ++i) {
        if (raised[i] != key) continue;
        if(page==PAGE_PERF)performance_key(i);
        else if(page==PAGE_SEQ && seq_layer==0 && i>=4){
            unsigned bit=1u<<(i-4);
            drum_mutes=i==10?0:drum_solo?(63u^bit):drum_mutes^bit;
        } else if (i < 4) {
            chain_run=false;
            select_scene(active_city,i);
            groove_publish();
        } else if (i < 10) {
            if (page != PAGE_SEQ && page != PAGE_EDIT) panel_select_layer(layer_order[i - 4]);
            panel_set_layers(qa_ready_mask ^ (1u << layer_order[i - 4]));
        } else {
            panel_all_layers();
        }
        panel_show();
        return 1;
    }
    return 0;
}

static void panel_clock(int direction)
{
    const unsigned next = panel_cycle(qa_source, direction, 3);
    if (next == qa_source) return;
    qa_source = next;
    qa_running=groove_enabled=qa_ticks=0;
    qa_clock_count=qa_beat_count=0;
    qa_clock_seen=false;
    ++qa_start_serial;
    panel_set_layers(qa_ready_mask);
}

static void panel_reset_city(unsigned city)
{
    const CityRecipe *recipe = city_get_recipe(city);
    static const uint8_t factory_swing[] = {10,14,12};
    groove_edits[city] = (GrooveEdit){recipe ? recipe->bpm : 132, 0, 0, 80, 80, 50, LEAD_CUTOFF_DEFAULT};
    city_tonic[city] = recipe ? recipe->tonic : 0;
    city_major[city] = 0;
    city_swing[city] = recipe ? recipe->swing : factory_swing[city < FACTORY_COUNT ? city : 0];
    city_bass_alien[city] = city_lead_alien[city] = 0;
    tempo_manual[city] = 0;
    ++edit_generation;
    for(unsigned j=0;j<LIVE_CAP;++j)
        if(step_shapes[j].key && record_city(step_shapes[j].key)==city)step_shapes[j]=(StepShape){0};
    city_ghost_grid[city]=1;
    city_lead_home[city] = 0;
    if (recipe)
        for (unsigned i = 0; i < LEAD_EDIT_COUNT; ++i)
            city_lead_home[city] |= ((uint32_t)recipe->lead_edits[i] & 63u) << (i * 6u);
    city_lead_borrowed[city] = city_lead_home[city];
    city_ghost_time_q12[city] = 0;
    city_ghost_offset[city] = 0;
    for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) {
        city_voice_edit[city][layer]=recipe?city_timbres[city_pattern_bank(city)].edits[layer]:0;
        layer_origin[city][layer] = (uint8_t)city;
        layer_variation[city][layer] = 0;
        panel_mix[city][layer][MIX_VOL] = 102;
        for (unsigned control = MIX_PAN; control < MIX_CONTROLS; ++control)
            panel_mix[city][layer][control] = 64;
    }
    memset(panel_eq[city],EQ_FLAT,sizeof panel_eq[city]);
    memset(panel_fx[city], 0, sizeof panel_fx[city]);
    for (unsigned slot = 0; slot < 32; ++slot) {
        panel_kick[city][slot] = 0;
        for (unsigned lane = 0; lane < 5; ++lane) panel_drum[city][lane][slot] = 0;
    }
}

static void panel_quiet_city_change(void)
{
    queued_city = CITY_COUNT;
    qa_running = 0;
    panel_set_layers(0);
}

static void panel_create_city(void)
{
    if (city_count >= CITY_COUNT) return;
    const unsigned city = city_count;
    unsigned recipe = (fm1_ticks() ^ fm1_ms) % RECIPE_COUNT + 1u;
    for (;;) {
        bool used = false;
        for (unsigned i = FACTORY_COUNT; i < city_count; ++i) used |= city_recipe[i] == recipe;
        if (!used) break;
        recipe = recipe % RECIPE_COUNT + 1u;
    }
    panel_quiet_city_change();
    city_recipe[city] = (uint8_t)recipe;
    panel_reset_city(city);
    ++city_count;
    city_select(city, false);
    ++lead_recall_serial;
}

static void panel_delete_city(void)
{
    if (active_city < FACTORY_COUNT) return;
    panel_quiet_city_change();
    uint8_t state[GROOVE_RECORD];
    groove_encode(state);
    const unsigned removed = active_city;
    const unsigned remaining = city_count - 1u;
    state[4] = 0;
    state[5] = (uint8_t)remaining;
    for (unsigned city = removed; city < remaining; ++city) {
        uint8_t *row = state + 8u + city * GROOVE_CITY_BYTES;
        memcpy(row, row + GROOVE_CITY_BYTES, GROOVE_CITY_BYTES);
    }
    for (unsigned city = 0; city < remaining; ++city) {
        uint8_t *row = state + 8u + city * GROOVE_CITY_BYTES;
        for (unsigned layer = 0; layer < LAYER_COUNT; ++layer) {
            const unsigned origin = row[105 + layer]&15;
            row[105 + layer] = (row[105+layer]&0xf0) | (uint8_t)(origin == removed ? city : origin > removed ? origin - 1u : origin);
        }
    }
    for(unsigned i=0;i<SHAPE_CAP;++i){
        StepShape v=step_shapes[i];
        unsigned city=record_city(v.key);
        if(v.key && city==removed)v=(StepShape){0};
        else if(v.key && city>removed)v.key-=3072;
        memcpy(state+SHAPE_START+i*6,&v,6);
    }
    (void)groove_decode(state, sizeof state, true);
}

static void panel_factory_reset(void)
{
    panel_quiet_city_change();
    if (reset_all_cities) {
        /* Removed cities must leave no persistent or session-only step keys. */
        memset(step_shapes, 0, sizeof step_shapes);
        draft.ready = draft.preview = false;
        active_city = 0;
        city_count = FACTORY_COUNT;
        for (unsigned city = 0; city < FACTORY_COUNT; ++city) panel_reset_city(city);
    } else {
        panel_reset_city(active_city);
    }
    lead_cutoff_turn(LEAD_CUTOFF_DEFAULT - lead_cutoff_position);
    groove_tone = groove_edits[active_city].tone;
    groove_publish();
    panel_publish();
    ++lead_recall_serial;
}

static void panel_adjust_global(int32_t direction)
{
    switch (global_row) {
    case GLO_RELEASE: tempo_manual[active_city] ^= (unsigned)direction & 1u; break;
    case GLO_SWING:
        city_swing[active_city] = groove_adjust(city_swing[active_city], direction, 0, 40);
        groove_publish();
        break;
    case GLO_BASS: city_bass_alien[active_city] ^= (unsigned)direction & 1u; break;
    case GLO_LEAD: city_lead_alien[active_city] ^= (unsigned)direction & 1u; break;
    case GLO_PALETTE:{
        uint8_t *choice=&palette_override[city_pattern_bank(active_city)];
        *choice=panel_cycle(*choice,direction,PALETTE_COUNT+1);
        break;
    }
    case GLO_SKIN: if(direction&1)prisma=!prisma; break;
    case GLO_CLOCK: panel_clock(direction); break;
    case GLO_RESET: reset_all_cities ^= (unsigned)direction & 1u; break;
    default: return;
    }
    panel_show();
}

static void panel_global_press(int32_t direction)
{
    if (global_row == GLO_SYSTEM) {
        if (direction > 0) {
            page = PAGE_LAB;
            lab_tab = LAB_SYSTEM;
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

static unsigned seq_current_slot(void){return groove_edits[active_city].scene+4u*layer_variation[active_city][0];}
static void panel_draft(unsigned knob,int direction)
{
    const unsigned slot=seq_current_slot();
    if(knob==0){
        const GroovePattern *p=&groove_patterns[city_pattern_bank(layer_origin[active_city][0])][slot&3][slot>>2];
        draft.preview=false;draft.ready=false;draft.city=active_city;draft.slot=slot;
        for(unsigned l=0;l<6;++l){
            draft.mask[l]=drum_edit_mask(active_city,l,slot);
            if(l!=1 && l!=4)continue;
            unsigned hits=p->hit[l]^draft.mask[l],start=(fm1_ticks()>>(l+1))&15u;
            int on=-1,off=-1;
            for(unsigned j=0;j<16;++j){unsigned i=(start+j)&15u;
                if(hits&(1u<<i)){if(on<0)on=(int)i;}else if(off<0)off=(int)i;
            }
            if(off>=0){draft.mask[l]^=1u<<off;if(on>=0)draft.mask[l]^=1u<<on;}
        }
        draft.ready=true;
    }else if(draft_matches(active_city,slot)){
        if(direction<0)draft.ready=draft.preview=false;
        else if(knob==1)draft.preview=true;
        else if(knob==2){
            remember(UNDO_STEP,0,slot);
            for(unsigned l=0;l<6;++l){
                volatile uint16_t *mask=l?&panel_drum[active_city][l-1][slot]:&panel_kick[active_city][slot];
                *mask=draft.mask[l];
            }
            draft.ready=draft.preview=false;
        }
    }
}
/* Editing VEL, TIME, ATK or REL on a step that is off switches the step on, so the edited hit is heard
 * without tapping the key a second time. */
static void panel_seq_activate_held(void)
{
    const unsigned slot=held_seq_slot, lane=held_seq_lane, bit=1u<<held_seq_step;
    const bool drafting=draft_matches(active_city,slot);
    const GroovePattern *g=&groove_patterns[city_pattern_bank(layer_origin[active_city][0])][slot&3][slot>>2];
    const uint16_t mask=g->hit[lane]^(drafting?draft.mask[lane]:drum_edit_mask(active_city,lane,slot));
    if(mask&bit)return;
    if(drafting)draft.mask[lane]^=bit;
    else if(lane)panel_drum[active_city][lane-1][slot]^=bit;
    else panel_kick[active_city][slot]^=bit;
}
static bool seq_held_valid(void)
{
    if(held_seq_step>=16 || held_seq_layer!=seq_layer || held_seq_city!=active_city)return false;
    return seq_layer?held_seq_variation==layer_variation[active_city][seq_layer]:held_seq_slot==seq_current_slot();
}
static void remember_held(void)
{
    if(!held_recorded && !draft_matches(active_city,held_seq_slot)){
        remember(UNDO_STEP,seq_layer,held_seq_slot);
        held_recorded=true;
    }
}
static void edit_note(unsigned knob,int motion)
{
    int value=melody_value(active_city,seq_layer,held_seq_variation,held_seq_step);
    int note=value>0?value:seq_layer==1?48:60;
    if(knob==0 || knob==2)note=groove_adjust(note,motion*(knob==2?12:1),24,96);
    if(knob==1){
        int modes[]={STEP_AUTO,note,STEP_REST,STEP_TIE};
        unsigned mode=value>0?1:value==STEP_REST?2:value==STEP_TIE?3:0;
        note=modes[panel_cycle(mode,motion,4)];
    }else if(knob==3)note=STEP_AUTO;
    shape_full=!melody_write(active_city,seq_layer,held_seq_variation,held_seq_step,note);
}
static void panel_seq_release(unsigned key)
{
    if(held_seq_step==16||key!=held_seq_key)return;
    held_recorded=false;
    if(page==PAGE_SEQ && seq_held_valid() && fm1_ms-held_seq_at<275u){
        remember_held();
        if(seq_layer){
            edit_note(1,1);held_seq_step=16;panel_show();return;
        }
        unsigned bit=1u<<held_seq_step;
        if(draft_matches(active_city,held_seq_slot))draft.mask[held_seq_lane]^=bit;
        else if(held_seq_lane)panel_drum[active_city][held_seq_lane-1][held_seq_slot]^=bit;
        else panel_kick[active_city][held_seq_slot]^=bit;
    }
    held_seq_step=16;panel_show();
}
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

static void panel_scan_knobs(void)
{
    const int32_t select=fm1_enc_take(ENC_SELECT);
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
    if(page==PAGE_LAB){lab_knobs(select);return;}
    if(page==PAGE_PERF){performance_knobs(select);return;}
    if(select && page==PAGE_SAVE){
        save_row=panel_cycle(save_row,select,SAVE_ROWS);
        save_kind=(save_row==SAVE_POINT || save_row==SAVE_DELETE_POINT)?RETURN_POINT_KIND:0;
        reset_target=active_city;
        save_action=save_row==SAVE_DELETE_POINT?2:save_kind && !point_available[save_kind] && point_present[save_kind] ? 1 : 0;save_confirm=false;panel_show();
    }
    if (select && page != PAGE_SAVE) {
        switch (page) {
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
                panel_select_layer(panel_layer_turn(selected_layer, select));
            } else {
                const unsigned count = panel_edit_count(selected_layer);
                if (count) edit_row = panel_cycle(edit_row, select, count);
            }
            break;
        case PAGE_SEQ:
            if (seq_layer == 0) drum_lane = panel_cycle(drum_lane, select, 6);
            else seq_layer = panel_layer_turn(seq_layer, select);
            break;
        default:
            panel_select_layer(panel_layer_turn(selected_layer, select));
            break;
        }
        panel_show();
    }
    const int32_t variation = fm1_enc_take(ENC_ALGORITHM);
    const int32_t preset = fm1_enc_take(ENC_PRESETS);
    if(page==PAGE_SAVE && variation){
        if(save_row==SAVE_RESET_CITY)reset_target=panel_cycle(reset_target,variation,city_count+1);
        else if(save_row==SAVE_MAIN)save_current_city=!save_current_city;
        else if(save_row==SAVE_POINT && point_available[RETURN_POINT_KIND] && point_present[RETURN_POINT_KIND])
            save_action=panel_cycle(save_action,variation,2);
        save_confirm=false;panel_show();
    }
    if (page == PAGE_GLO && variation) {
        global_confirmation = 0;
        panel_adjust_global(variation);
    }
    if ((page == PAGE_GLO || page == PAGE_SAVE) && preset) {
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
        } else if (variation && page == PAGE_EDIT) {
            if (variation & 1) *panel_voice_edits() ^= 1u << (24u + edit_row);
            panel_show();
        } else if (variation && page != PAGE_EDIT) {
            const unsigned layer = page == PAGE_SEQ ? seq_layer : selected_layer;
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
            const unsigned city = city_turn(queued_city < CITY_COUNT ? queued_city : active_city, preset);
            if (groove_enabled || qa_running) {
                queued_city = city == active_city ? CITY_COUNT : city;
                panel_show();
            } else {
                city_select(city, true);
                panel_show();
            }
        }
    }
    unsigned context=(knob_bank<<16)+page+(selected_layer<<4)+(active_city<<8);
    if(context!=knob_context){memset(knob_sign,0,sizeof knob_sign);memset(knob_frac,0,sizeof knob_frac);memset(knob_speed,0,sizeof knob_speed);knob_context=context;}
    for(unsigned knob=0;knob<4;knob++){
        int32_t motion=fm1_enc_take(ENC_KNOB1+knob);
        if(!motion)continue;
        if (page == PAGE_SEQ) {
            if(held_seq_step<16){
                if(!seq_held_valid() || fm1_ms-held_seq_at<275u)continue;
                remember_held();
                if(seq_layer)edit_note(knob,motion);
                else{
                    unsigned s=held_seq_slot,l=held_seq_lane,t=held_seq_step;
                    if(step_bank==1)shape_full=!rule_edit(rule_key(active_city,s,l,t),knob,motion);
                    else shape_full=!shape_set(step_bank?lock_key(active_city,s,t):step_key(active_city,s,l,t),knob,motion);
                    if(!shape_full && step_bank!=2)panel_seq_activate_held();
                }
            }else if (knob == 3) seq_layer = panel_layer_turn(seq_layer, motion);
            else if(seq_layer==0)panel_draft(knob,motion);
            else continue;
            panel_show();
        } else if (page == PAGE_HOME || page == PAGE_STAGE || page == PAGE_MIX || page == PAGE_FX) {
            uint8_t *value = knob_bank==BANK_EQ ? panel_eq[active_city][selected_layer] : knob_bank==BANK_FX ? panel_fx[active_city][selected_layer]
                                             : panel_mix[active_city][selected_layer];
            const unsigned layers=qa_ready_mask;
            const unsigned previous = value[knob];
            int32_t step=panel_knob_motion(knob,motion,false);
            if(page==PAGE_MIX && mix_calibration){panel_show();continue;}
            value[knob] = groove_adjust(value[knob], step,0,knob_bank==BANK_EQ?15:127);
            if (knob_bank==BANK_MIX && knob == MIX_VOL) {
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
        } else if (page == PAGE_GLO) {
            global_confirmation = 0;
            /* Preserve the physical knob assignment across the grouped rows. */
            static const unsigned rows[]={GLO_RELEASE,GLO_SWING,GLO_BASS,GLO_LEAD};
            global_row=rows[knob];
            panel_adjust_global(motion);
        } else if (page == PAGE_SCL && knob < 2) {
            if (knob == 0) city_tonic[active_city] = (uint8_t)panel_cycle(city_tonic[active_city], motion, 12);
            else city_major[active_city] ^= (unsigned)motion & 1u;
            groove_publish();
            panel_show();
        }
    }
}

static bool panel_buttons(uint32_t b, uint32_t released)
{
    /* A hold belongs to the page where it started. Other buttons cancel it. */
    const uint32_t rec=1u<<BTN_REC;
    if(rec_gesture && ((b&~rec) || page!=(rec_gesture==REC_SKIN?PAGE_HOME:PAGE_LAB))){
        rec_gesture=REC_IDLE;
        tool_menu=false;
        panel_show();
    }
    if((b&rec) && (page==PAGE_EDIT || page==PAGE_STAGE)){
        tempo_direction=0;
        lab_tab=page==PAGE_STAGE?LAB_SCOPE:LAB_MATRIX;
        page=PAGE_LAB;stage_enabled=false;panel_show();return false;
    }
    if(b==rec && !edit_held && (page==PAGE_HOME || (page==PAGE_LAB && lab_tab!=LAB_SYSTEM))){
        rec_at=fm1_ms;
        rec_gesture=page==PAGE_HOME?REC_SKIN:REC_TOOL;
    }
    if(rec_gesture==REC_SKIN && fm1_ms-rec_at>=SKIN_HOLD_MS){
        prisma=!prisma;
        rec_gesture=REC_IDLE;
        panel_show();
    }
    if(rec_gesture==REC_TOOL && !tool_menu && fm1_ms-rec_at>=TOOL_HOLD_MS){
        tool_choice=lab_tab;
        tool_menu=true;
        panel_show();
    }
    if(released&rec){
        if(rec_gesture==REC_TOOL){
            lab_tab=tool_menu?tool_choice:(lab_tab+1u)%LAB_COUNT;
            tool_menu=false;
            panel_show();
        }
        rec_gesture=REC_IDLE;
    }
    if(page==PAGE_SEQ && held_seq_step==16 && (b&(1u<<BTN_REC))){
        undo_apply();return false;
    }
    if(page==PAGE_PERF && (b&(1u<<BTN_LFO))){
        if(undo.kind==UNDO_CHAIN)undo_apply();
        return false;
    }
    if(b&(1u<<BTN_ARP)){
        arp_on = page != PAGE_PERF;
        page = arp_on ? PAGE_PERF : PAGE_HOME;
        perf_focus=PERF_PLAY;panel_event=0;panel_show();return false;
    }
    if(page==PAGE_PERF){
        if(b&((1u<<BTN_REC)|(1u<<BTN_SEL)|(1u<<BTN_ENV)))panel_event=0;
        if(b&(1u<<BTN_REC))perf_focus=PERF_FILL;
        if(b&((1u<<BTN_SEL)|(1u<<BTN_ENV)))perf_focus=PERF_MIDI;
        if(b&(1u<<BTN_REC)){fill_queued=!fill_queued;panel_show();}
        if(b&(1u<<BTN_SEL)){learn_armed=!learn_armed;panel_show();return false;}
        if(b&(1u<<BTN_ENV)){learned_cc[learn_target]=0;learn_armed=false;panel_show();}
    }
    if(page==PAGE_SEQ && (b&(1u<<BTN_REC)) && seq_held_valid() && fm1_ms-held_seq_at>=275u){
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
        tempo_direction = 0;
        panel_show();
        return false;
    }
    if(page==PAGE_MIX){
        if(b&(1u<<BTN_REC)){
            mix_calibration=!mix_calibration;knob_context=~0u;
            if(mix_calibration){memset(knob_peak,0,sizeof knob_peak);memset(knob_total,0,sizeof knob_total);mdma_audio_max_ticks=0;}
            panel_show();
        }
    }
    const unsigned previous_listen=listen_mask;
    const unsigned audition=(1u<<BTN_LFO)|(1u<<BTN_ENV);
    if(page==PAGE_HOME || page==PAGE_STAGE || page==PAGE_MIX)
        audition_buttons=(audition_buttons|(b&audition))&~released;
    else audition_buttons=0;
    listen_mask=(audition_buttons&(1u<<BTN_ENV))?63u^(1u<<selected_layer):
        (audition_buttons&(1u<<BTN_LFO))?1u<<selected_layer:63u;
    if(previous_listen!=listen_mask)panel_show();
    if (b & (1u << BTN_HOME)) {
        page = page==PAGE_HOME?PAGE_STAGE:page==PAGE_STAGE?PAGE_MIX:PAGE_HOME;
        stage_enabled = page == PAGE_STAGE;
        panel_show();
    }
    if (b & (1u << BTN_FX)) {if(!mix_page()){page=PAGE_HOME;stage_enabled=false;knob_bank=BANK_FX;} else knob_bank=(knob_bank+1)%3; panel_show();}
    if (b & (1u << BTN_EDIT)) {
        edit_held = true;
        edit_used = panel_modal();
        edit_at = fm1_ms;
    }
    if (released & (1u << BTN_EDIT)) {
        if(help_visible){help_visible=false;edit_used=true;panel_show();}
        if (edit_held && !edit_used && !panel_modal() && fm1_ms-edit_at<500u) {
            page = page == PAGE_EDIT ? PAGE_HOME : PAGE_EDIT;

            panel_show();
        }
        edit_held = false;
    }
    if (b & (1u << BTN_SEQ)) {
        seq_held = true;
        seq_fill_gesture = mix_page();
        seq_fired = false;
        seq_at = fm1_ms;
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
        page = page == PAGE_GLO ? PAGE_HOME : PAGE_GLO;
        global_confirmation = 0;
        panel_show();
    }
    const int direction = b & (1u << BTN_OCT_UP) ? 1 :
                          b & (1u << BTN_OCT_DOWN) ? -1 : 0;
    if (page == PAGE_SAVE) {
        if (direction < 0) {
            save_confirm = false;
        } else if (direction > 0) {
            if(save_row==SAVE_DELETE_POINT && point_available[RETURN_POINT_KIND] && !point_present[RETURN_POINT_KIND]){
                panel_set_notice("POINT EMPTY");return false;
            }
            if (save_kind && !point_available[save_kind] && !(point_present[save_kind] && save_action==1)) {
                panel_set_notice(point_block_reason[save_kind] ? point_block_reason[save_kind] : "FLASH OFFLINE");
                return false;
            }
            if(save_row==SAVE_RESET_CITY && save_confirm){
                save_confirm=false;
                if(mdma_store_pending(&groove_store)){groove_show("SAVE BUSY");return false;}
                if(!groove_save_ready)groove_show("SAVE BLOCKED");
                else{
                    uint8_t before[GROOVE_RECORD],after[GROOVE_RECORD];
                    panel_quiet_city_change();
                    groove_edits[active_city].lead=(uint8_t)lead_cutoff_position;
                    groove_encode(before);
                    for(unsigned c=0;c<city_count;++c)
                        if(reset_target==city_count || reset_target==c)panel_reset_city(c);
                    groove_encode(after);
                    groove_decode(before,sizeof before,true);
                    reset_pending=request_city_write(0,after,sizeof after);
                    groove_show(reset_pending?"SAVING RESET":"RESET FAILED");
                }
                panel_show();return false;
            }
            if (save_confirm) {
                save_confirm = false;
                panel_show();
                return true;
            }
            save_confirm = true;
        }
        if (direction) panel_show();
        return false;
    }
    if (b & (1u << BTN_SEL)) {
        page = page == PAGE_SCL ? PAGE_HOME : PAGE_SCL;
        panel_show();
    }
    if (b & (1u << BTN_PLAY)) panel_set_layers(qa_ready_mask ^ (GROOVE_DRUMS | GROOVE_BASS));
    if (b & ((1u << BTN_SEL) | (1u << BTN_PLAY)))
        panel_show();
    GrooveEdit *edit = &groove_edits[active_city];
    /* Keep the active editor and slot. SEQ has its own layer cursor. */
    if (page == PAGE_EDIT || page == PAGE_LAB || page == PAGE_SEQ) {
        tempo_direction = 0;
        if (!direction) return false;
        if (page == PAGE_SEQ) {
            if (held_seq_step < 16) return false;
            seq_layer = panel_layer_turn(seq_layer, direction);
        } else {
            if (page == PAGE_LAB && !lab_uses_layer()) return false;
            panel_select_layer(panel_layer_turn(selected_layer, direction));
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
                tempo_direction = 0;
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
    tempo_direction = 0;
    if (!direction) return false;
    panel_global_press(direction);
    return false;
}
