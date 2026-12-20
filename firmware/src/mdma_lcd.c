/* SPDX-License-Identifier: GPL-3.0-only */
/* Native 240 × 240 rendering. Both skins consume the same panel state. */
#include "mdma_lcd_font.h"
#include "mdma_palette.h"

#define PANEL_BG C_BLACK
#define PANEL_ROW (prisma?display_palette->row:RGB(16,16,16))
#define PANEL_DIM (prisma?RGB(56,60,64):RGB(42,42,42))
#define PANEL_OFF RGB(184,191,192)
#define PANEL_HIT RGB(218,222,231)

static const uint8_t layer_order[] = {0,1,4,2,3,5}; /* display order, mapped to MIDI order */
#define SUCCESS RGB(70,255,161)
static const uint16_t classic_layers[]={RGB(251,181,99),RGB(166,203,224),RGB(228,212,142),
                                       RGB(241,164,192),RGB(128,224,204),RGB(185,211,154)};
static const uint16_t prisma_layers[]={RGB(255,150,62),RGB(118,202,255),RGB(255,227,69),
                                      RGB(255,113,183),RGB(47,243,222),RGB(177,223,111)};
#define layer_ink (prisma?prisma_layers:classic_layers)
static const uint16_t scene_ink[] = {RGB(140,255,0), RGB(255,196,0), RGB(255,92,138), RGB(160,204,255)};
static const char *const scene_names[] = {"INTRO","GROOVE","TENSION","PEAK"};
static const char *const note_names[] = {"A","A#","B","C","C#","D","D#","E","F","F#","G","G#"};
static const char *const lcd_cities[] = {"B@ZIOS","RIO","IBIZA"};
static const char *panel_city_name(unsigned city)
{
    const CityRecipe *recipe = city_get_recipe(city);
    return recipe ? recipe->name : lcd_cities[city < FACTORY_COUNT ? city : 0];
}

static uint16_t panel_city_colour(unsigned city)
{
    return city_palette(city)->accent;
}

static const char *const drum_names[] = {"KICK","HAT","OPEN","CLAP","PERC","NOISE"};
static const char *panel_notice;
static uint32_t panel_notice_until;
static unsigned visible_levels[LAYER_COUNT], visible_playhead = 16u;
static uint32_t panel_live_at;


enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT };

static unsigned panel_text_length(const char *text)
{
    unsigned size = 0;
    while (text[size]) ++size;
    return size;
}

static int panel_text(int x, int baseline, unsigned scale, uint16_t colour, unsigned align, const char *text)
{
    const unsigned length = panel_text_length(text);
    if (!length) return x;
    const int width = (int)((length * 6u - 1u) * scale);
    if (align == ALIGN_RIGHT) x -= width;
    if (align == ALIGN_CENTER) x -= width / 2;
    const int y = baseline - 7 * (int)scale + 1;
#ifdef MDMA_TEXT_BOUNDS
    MDMA_TEXT_BOUNDS(x,y,width,7*(int)scale,text);
#endif
    for (; *text; ++text, x += 6 * (int)scale) {
        const unsigned letter = (uint8_t)*text;
        const unsigned base = letter == '~' || letter == '`' ? 'A' : letter == '^' ? 'O' : letter;
        const uint8_t *bits = lcd_glyphs[(base >= 32 && base <= 126 ? base : '?') - 32];
        for (unsigned column = 0; column < 5; ++column)
            for (unsigned row = 0; row < 7; ++row)
                if ((bits[column] >> row) & 1u)
                    cv_rect(x + (int)(column * scale), y + (int)(row * scale), scale, scale, colour);
        if (letter == '@' || letter == '~' || letter == '^' || letter == '`') {
            cv_rect(x + (int)scale, y - (int)scale, scale, scale, colour);
            cv_rect(x + 2 * (int)scale, y - 2 * (int)scale, scale, scale, colour);
            if (letter == '^') cv_rect(x + 3 * (int)scale, y - (int)scale, scale, scale, colour);
            if (letter == '`') cv_rect(x + 3 * (int)scale, y - 2 * (int)scale, scale, scale, colour);
        }
    }
    return x;
}

static void panel_box(int x, int y, int width, int height, uint16_t colour)
{
    cv_rect(x, y, width, 1, colour);
    cv_rect(x, y + height - 1, width, 1, colour);
    cv_rect(x, y + 1, 1, height - 2, colour);
    cv_rect(x + width - 1, y + 1, 1, height - 2, colour);
}

#include "mdma_prisma.c"

static void panel_row(int y, int height, bool selected, uint16_t colour)
{
    if(prisma){
        soft_rect(6,y,228,height,selected?colour:PANEL_ROW);
        if(selected){
            const uint16_t tint=(colour>>3)&RGB(24,28,24);
            soft_rect(7,y+1,226,height-2,PANEL_ROW|tint);
        }
        return;
    }
    cv_rect(8, y, 224, height, PANEL_ROW);
    if(selected){
        panel_box(8,y,224,height,colour);
        cv_rect(9,y+2,2,height-4,colour);
    }
}

static char *panel_uint(char *out, unsigned value)
{
    char digits[10];
    unsigned count = 0;
    do {
        digits[count++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value);
    while (count) *out++ = digits[--count];
    *out = 0;
    return out;
}

static unsigned panel_master_level(void)
{
    const unsigned step = ((unsigned)master_q12 + 16u) >> 5;
    return step > 128u ? 128u : step;
}

#define ALERT RGB(255,104,96)
static const char *panel_status(void)
{
    if(safe_boot)return "SAFE";
    if(page==PAGE_SAVE && !groove_save_ready)return "LOCK";
    if(qa_source)return qa_running?(qa_source==1?"USB":"TRS"):"WAIT";
    return 0;
}

static void panel_header(const char *title, uint16_t colour)
{
    const uint16_t city = panel_city_colour(active_city);
    const unsigned bpm = qa_source && qa_running ? qa_external_bpm : groove_edits[active_city].bpm;
    char tempo[12] = "BPM ";
    panel_uint(tempo + 4, bpm);
    const char *note = note_names[city_tonic[active_city]];
    char key[12] = "KEY ";
    char *suffix = key + 4;
    while (*note) *suffix++ = *note++;
    memcpy(suffix, city_major[active_city] ? " MAJ" : " MIN", 5);
    char master[17] = "MASTER ";
    const unsigned level = panel_master_level();
    if (level) {
        const unsigned db = (unsigned)-panel_master_db[level];
        char *start = master + 7;
        if (db) *start++ = '-';
        char *end = panel_uint(start, db / 10u);
        *end++ = '.';
        *end++ = (char)('0' + db % 10u);
        memcpy(end, " DB", 4);
    } else {
        memcpy(master + 7, "MUTE", 5);
    }

    /* Fixed columns. Status replaces the BPM label, never the title. */
    if(prisma)prisma_word(8,4,title,2,colour);
    else panel_text(8,19,2,colour,ALIGN_LEFT,title);
    if(groove_enabled || qa_running){
        for(int x=0;x<6;x++)cv_rect(138+x,7+x,1,11-2*x,SUCCESS);
    }else cv_rect(138,9,6,6,PANEL_OFF);
    const char *status=panel_status();
    if(status){
        const uint16_t flag=safe_boot || (page==PAGE_SAVE && !groove_save_ready)?ALERT:scene_ink[1];
        cv_rect(147,6,32,14,flag);
        panel_text(163,16,1,C_BLACK,ALIGN_CENTER,status);
    }else panel_text(178,16,1,PANEL_OFF,ALIGN_RIGHT,"BPM");
    if(prisma)prisma_word(233-16*panel_text_length(tempo+4),4,tempo+4,2,C_WHITE);
    else panel_text(232,19,2,C_WHITE,ALIGN_RIGHT,tempo+4);

    /* The whole left column is reserved for the pending destination.
     * Keep the current tempo and key until audio crosses the bar line. */
    const unsigned next=queued_city;
    if(next<CITY_COUNT){
        cv_rect(8,25,30,12,scene_ink[1]);
        panel_text(23,34,1,C_BLACK,ALIGN_CENTER,"NEXT");
        panel_text(43,34,1,scene_ink[1],ALIGN_LEFT,">");
        panel_text(54,34,1,C_WHITE,ALIGN_LEFT,panel_city_name(next));
    }else panel_text(8,34,1,city,ALIGN_LEFT,panel_city_name(active_city));
    panel_text(166,34,1,PANEL_OFF,ALIGN_RIGHT,key+4);
    if(prisma)prisma_word(233-8*panel_text_length(master+7),26,master+7,1,C_WHITE);
    else panel_text(232,34,1,C_WHITE,ALIGN_RIGHT,master+7);
}

static void panel_context(const char *label,uint16_t colour)
{
    if(queued_city>=CITY_COUNT)panel_text(95,34,1,colour,ALIGN_CENTER,label);
}

static void panel_hint(const char *text,uint16_t ink)
{
    if(prisma)soft_rect(6,215,228,20,PANEL_ROW);
    else panel_box(8,215,224,20,PANEL_DIM);
    panel_text(120,228,1,ink,ALIGN_CENTER,text);
}

static void panel_confirm(bool notice,uint16_t accent)
{
    const int x=notice?69:15;
    panel_box(x,165,102,21,PANEL_OFF);
    panel_text(x+51,178,1,C_WHITE,ALIGN_CENTER,notice?"OCT- BACK":"OCT- CANCEL");
    if(notice)return;
    if(prisma)soft_rect(123,165,102,21,accent);
    else panel_box(123,165,102,21,accent);
    panel_text(174,178,1,prisma?C_BLACK:accent,ALIGN_CENTER,"OCT+ CONFIRM");
}

static void panel_footer(int y, bool right)
{
    const unsigned origin = layer_origin[active_city][selected_layer];
    const bool borrowed = origin != active_city;
    const char *name = layer_label[selected_layer];
    const int width = (int)((panel_text_length(name) + 2u + (borrowed ? panel_text_length(panel_city_name(origin)) + 3u : 0u)) * 6u - 1u);
    int x = right ? 232 - width : 8;
    x = panel_text(x, y, 1, layer_ink[selected_layer], ALIGN_LEFT, "> ");
    x = panel_text(x, y, 1, layer_ink[selected_layer], ALIGN_LEFT, name);
    if (borrowed) {
        x = panel_text(x, y, 1, layer_ink[selected_layer], ALIGN_LEFT, right ? " - " : knob_bank==BANK_ENV?"*":" * ");
        panel_text(x, y, 1, panel_city_colour(origin), ALIGN_LEFT, panel_city_name(origin));
    }
}

static const char *const tone_labels[6][4]={
    {"TONE","DECAY","PUNCH","DRIVE"},{"CUTOFF","RES","ENV AMT","ENV TIME"},
    {"CUTOFF","RES","DECAY","DETUNE"},{"CUTOFF","RES","GLIDE","GHOST"},
    {"CUTOFF","MIST","DRIFT","FADE"},{"CUTOFF","RES","DECAY","SWEEP"}
};

static const char *const mod_sources[]={"OFF","SINE","TRI","ENV","VEL","HOLD"};
static const char *const mod_targets[]={"VOL","PAN","FLT","RES","REV","DLY","PHS","SAT","PITCH"};
static const char *stage_label(unsigned i)
{
    static const char *const eq[]={"LOW","LOW MID","HIGH MID","HIGH"};
    static const char *const env[]={"ATTACK","DECAY","SUSTAIN","RELEASE"};
    static const char *const color[]={"DRUMS","BASS","PLUCK","LEAD"};
    static const char *const lfo[]={"ROUTE","TARGET","DEPTH","RATE"};
    return knob_bank==BANK_SOUND?tone_labels[selected_layer][i]:knob_bank==BANK_ENV?env[i]:
        knob_bank==BANK_LFO?lfo[i]:knob_bank==BANK_COLOR?color[i]:
        knob_bank==BANK_EQ?eq[i]:knob_bank==BANK_FX?fx_label[i]:mix_label[i];
}

static void panel_card(unsigned i,int x,int y)
{
    static const char *const gestures[]={"TONE","ECHO","SPACE","DRIVE"};
    const bool live=gesture_active || live_ready, tone=sound_bank() && !live;
    const bool fx=knob_bank==BANK_FX, eq=knob_bank==BANK_EQ && !live;
    const bool pan=knob_bank==BANK_MIX && i==MIX_PAN && !live;
    const bool lfo=knob_bank==BANK_LFO && !live;
    const unsigned l=selected_layer;
    const uint8_t *values = fx ? panel_fx[active_city][l] : panel_mix[active_city][l];
    const uint16_t colour = live?display_palette->accent:knob_bank==BANK_COLOR?layer_ink[i]:layer_ink[l];
    const bool off=!live && (fx || (knob_bank==BANK_MIX && i==MIX_VOL)) && !values[i];
    if(prisma)soft_rect(x,y,55,26,PANEL_ROW);
    else{
        cv_rect(x,y+1,55,24,PANEL_ROW);
        panel_box(x,y+1,55,24,off?PANEL_DIM:colour);
    }
    panel_text(x+27,y+10,1,off?PANEL_OFF:colour,ALIGN_CENTER,live?gestures[i]:stage_label(i));
    int amount=live?live_gesture[i]:tone?lead_edit_detent(*panel_voice_edits(),i):
        eq?(int)panel_eq[active_city][l][i]-EQ_FLAT:pan?values[i]-64:values[i];
    if(!live && knob_bank==BANK_ENV){
        ModContour c=contours[l];amount=i==0?c.a:i==1?c.d:i==2?c.s:c.r;
    }else if(!live && knob_bank==BANK_COLOR)amount=studio[DRUM_BODY+i];
    else if(lfo){
        ModRoute r=routes[l][lab_slot];
        if(i<2){
            static const char *const slots[]={"A","B","C","D"};
            panel_text(x+27,y+21,1,C_WHITE,ALIGN_CENTER,i?mod_targets[r.target]:slots[lab_slot]);
            return;
        }
        amount=i==2?r.depth:r.rate;
    }
    if(!prisma){
        char value[9],*digits=value;
        if(live || eq || tone || (lfo && i==2)){
            if(amount)*digits++=amount<0?'-':'+';
        }else if(pan && amount)*digits++=amount<0?'L':'R';
        if(pan && !amount)memcpy(value,"C",2);
        else if(lfo && i==3){
            char *end=panel_uint(value,amount/10);
            *end++='.';*end++='0'+amount%10;*end=0;
        }else panel_uint(digits,(unsigned)(amount<0?-amount:amount));
        panel_text(x+51,y+21,1,C_WHITE,ALIGN_RIGHT,off?"OFF":value);
    }
    /* Use the full width on Prisma. Preserve a true center detent even
     * though the negative and positive EQ ranges are asymmetric. */
    const int width=prisma?46:live || lfo?19:24;
    const int mid=width/2;
    const int start=(live || tone || eq || pan || (lfo && i==2))?mid:0;
    const int end=live?mid+amount*mid/100:tone?mid+amount*mid/20:
        eq?mid+amount*mid/(amount<0?9:6):lfo?(i==2?mid+amount*mid/127:amount*width/120):
        (width*(pan?amount+64:amount)+63)/127;
    cv_rect(x+4,y+17,width,3,PANEL_DIM);
    if(off)return;
    cv_rect(x+4+(start<end?start:end),y+17,start<end?end-start:start-end,3,colour);
    if(start)cv_rect(x+4+start,y+16,1,5,PANEL_OFF);
    cv_rect(x+4+(end==width?width-1:end),y+16,1,5,colour);
}

/* Four quarter notes in the strip above the cards. A beat only needs a
 * 38 x 7 update, even when the map itself is frozen. */
static unsigned visible_beat;
static unsigned panel_beat(void)
{
    const unsigned position=panel_drum_position;
    return groove_enabled && position!=~0u?(position>>2)&3u:4u;
}

static void panel_pulse(int x,int y,unsigned beat)
{
    for(unsigned i=0;i<4;i++){
        const bool current=i==beat;
        cv_rect(x+10*i,y+(current?0:2),8,current?7:3,current?display_palette->accent:PANEL_DIM);
    }
}

static int panel_cards_baseline(void)
{
    return page==PAGE_HOME || page==PAGE_FX?204:51;
}

/* Keep the pulse aligned across all performance banks. */
static int panel_pulse_x(void)
{
    return 134;
}

static void panel_cards(void)
{
    const int y=panel_cards_baseline();
    if(page==PAGE_HOME && (take_active || panel_event)){
        panel_text(120,y,1,take_active?ALERT:C_WHITE,ALIGN_CENTER,
            take_active?(record_monitor?"REC   SEL KEEP   REC CANCEL":"MONITOR OFF   SEL KEEP   REC CANCEL"):panel_event);
    }else if(gesture_active || live_ready){
        panel_text(8,y,1,C_WHITE,ALIGN_LEFT,gesture_active?"RELEASE EDIT TO END":"TURN KNOB1-KNOB4");
        panel_text(232,y,1,display_palette->accent,ALIGN_RIGHT,"LIVE MIX");
    }else{
        if(knob_bank==BANK_COLOR)panel_text(8,y,1,C_WHITE,ALIGN_LEFT,"GLOBAL");
        else panel_footer(y,false);
        const char *name=bank_names[knob_bank];
        static const char *const sources[]={"LFO OFF","LFO SINE","LFO TRI","LFO ENV","LFO VEL","LFO HOLD"};
        if(knob_bank==BANK_LFO)name=sources[routes[selected_layer][lab_slot].source];
        if(knob_bank==BANK_ENV && envelope_slot(selected_layer)==4)name="ENV OFF";
        panel_text(232,y,1,knob_bank==BANK_COLOR?C_WHITE:layer_ink[selected_layer],ALIGN_RIGHT,name);
    }
    if(page!=PAGE_HOME || (!take_active && !panel_event))panel_pulse(panel_pulse_x(),y-6,visible_beat);
    for(unsigned i=0;i<4;i++)panel_card(i,8+56*i,210);
}

static void panel_fill_banner(int x, int y, unsigned align)
{
    const char *label = fill_active ? "FILL" : fill_queued ? "FILL QUEUED" : 0;
    if (label) panel_text(x, y, 1, layer_ink[0], align, label);
}

/* Momentary solo (LFO) or mute (ENV) of the selected layer while the button is held. */
static void panel_play_context(const char *idle)
{
    if(queued_city<CITY_COUNT)return;
    const unsigned all=63u, mask=listen_mask&all;
    if(mask==all){
        if(fill_active || fill_queued)panel_fill_banner(95,34,ALIGN_CENTER);
        else panel_context(gesture_active?"ALL LAYERS":idle,PANEL_OFF);
        return;
    }
    const bool solo=(mask&(mask-1u))==0u;
    static const char *const solos[]={"DRUMS SOLO","BASS SOLO","PLUCK SOLO","LEAD SOLO","AMB SOLO","SPARKS SOLO"};
    static const char *const mutes[]={"DRUMS MUTE","BASS MUTE","PLUCK MUTE","LEAD MUTE","AMB MUTE","SPARKS MUTE"};
    panel_context(solo?solos[selected_layer]:mutes[selected_layer],layer_ink[selected_layer]);
}

static unsigned panel_scene(void)
{
    return groove_edits[active_city].scene;
}

static void panel_home(void)
{
    const unsigned scene=panel_scene();
    panel_header(scene_names[scene],layer_ink[0]);
    panel_play_context(take_active?(take_steps?"RECORDING":"PLAY KEYS"):
        sound_bank()?"EDIT + FX":knob_bank==BANK_ENV?"EDIT+ENV":knob_bank==BANK_LFO?"LFO TYPE":knob_bank==BANK_MIX?"HOLD GLO":"");
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = layer_order[i];
        const int y = 42 + 25 * (int)i;
        const bool selected=layer==selected_layer, on=qa_ready_mask&(1u<<layer);
        const bool muted=!(listen_mask&(1u<<layer));
        const uint16_t accent=layer_ink[layer], ink=on && !muted?C_WHITE:PANEL_OFF;
        const char v[]={'V',(char)('1'+layer_variation[active_city][layer]),0};
        if(prisma){
            const uint16_t tint=(accent>>2)&RGB(56,60,56);
            soft_rect(6,y,228,23,on && !muted?tint:PANEL_ROW);
            if(selected)soft_rect(6,y,79,23,accent);
            prisma_word(15,y+6,layer_label[layer],1,selected?C_BLACK:ink);
            for(unsigned k=0;k<8;k++){
                const bool here=k==layer_variation[active_city][layer];
                cv_rect(90+4*k,y+(here?7:10),3,here?8:3,here?accent:PANEL_DIM);
            }
        }else{
            panel_row(y,23,selected,accent);
            panel_text(32,y+13,1,selected?accent:ink,ALIGN_LEFT,layer_label[layer]);
            panel_text(93,y+13,1,ink,ALIGN_LEFT,v);
        }
        char key[3];
        panel_uint(key,i+5u);
        if(!prisma)panel_text(20,y+13,1,accent,ALIGN_CENTER,key);
        panel_text(128,y+13,1,muted?ALERT:ink,ALIGN_LEFT,muted?"MUTE":on?"ON":"OFF");
        cv_rect(171,y+8,55,6,PANEL_DIM);
        cv_rect(171,y+8,visible_levels[layer],6,prisma || selected?accent:C_WHITE);
    }
    panel_cards();
}

#include "mdma_map_lcd.c"

#include "mdma_seq_lcd.c"

static void panel_scl(void)
{
    static const unsigned scale_mask[2] = {
        (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),
        (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<11)
    };
    const unsigned root = city_tonic[active_city], major = city_major[active_city];
    const uint16_t colour = panel_city_colour(active_city);
    panel_header("SCALE", colour);
    panel_hint("KNOB1 ROOT  KNOB2 MODE  REC TUNING",PANEL_OFF);
    char heading[20];
    const unsigned prefix = panel_text_length(note_names[root]);
    memcpy(heading, note_names[root], prefix);
    memcpy(heading + prefix, major ? " NATURAL MAJOR" : " NATURAL MINOR", 15);
    panel_text(120,92,2,colour,ALIGN_CENTER,heading);
    for (unsigned i = 0; i < 12; ++i) {
        const int x = 9 + 224 * i / 12;
        const bool in_scale = scale_mask[major] & (1u << ((i + 12u - root) % 12u));
        cv_rect(x, 115, 16, 54, i == root ? C_WHITE : in_scale ? colour : PANEL_DIM);
        panel_text(x + 8, 181, 1, i == root ? C_WHITE : PANEL_OFF, ALIGN_CENTER, note_names[i]);
    }
}

static void panel_edit(void)
{
    const unsigned layer = selected_layer;
    const uint16_t colour = layer_ink[layer];

    panel_header("EDIT",colour);
    panel_context(layer_label[layer],colour);
    const unsigned count = panel_edit_count(layer);
    for (unsigned i = 0; i < count; ++i) {
        const int y = 44 + 42 * (int)i;
        const bool selected = i == edit_row;
        static const char *const names[6][4]={
            {"TONE","DECAY","PUNCH","DRIVE"},{"CUTOFF","RESONANCE","ENVELOPE AMOUNT","ENVELOPE DECAY"},
            {"CUTOFF","RESONANCE","DECAY","DETUNE"},{"CUTOFF","RESONANCE","GLIDE","GHOST RATE"},
            {"CUTOFF","MIST","DRIFT","FADE"},{"CUTOFF","RESONANCE","DECAY","SWEEP"}
        };
        static const char *const types[6][4][2]={
            {{"SHELF","TILT"},{"NATURAL","GATED"},{"BODY","CLICK"},{"SOFT CLIP","HARD CLIP"}},
            {{"LOW PASS","BAND PASS"},{"CLASSIC","SOFT"},{"RISE","DIP"},{"NATURAL","SHORT"}},
            {{"LOW PASS","BAND PASS"},{"CLASSIC","SOFT"},{"NATURAL","SHORT"},{"NARROW","WIDE"}},
            {{"LOW PASS","BAND PASS"},{"CLASSIC","SOFT"},{"SMOOTH","LINEAR"},{"FREE","SYNCED"}},
            {{"LOW PASS","HIGH PASS"},{"STEADY","BREATH"},{"SINE","TRIANGLE"},{"SLOW","QUICK"}},
            {{"LOW PASS","BAND PASS"},{"CLASSIC","SOFT"},{"NATURAL","SHORT"},{"RISE","FALL"}}
        };
        const uint32_t packed=*panel_voice_edits();
        const char *label=names[layer][i], *mode=types[layer][i][(packed>>(24u+i))&1u];
        if(layer==3 && i==LEAD_EDIT_RATE && city_ghost_grid[active_city] && !(packed&(1u<<(24+i))))mode="GRID";
        const unsigned value=(unsigned)(lead_edit_detent(packed,i)+20)*127u/40u;
        panel_row(y,38,selected,colour);
        char number[5];
        panel_uint(number,value);
        char knob[]="KNOB1";
        knob[4]+=(char)i;
        panel_text(15,y+11,1,selected?colour:PANEL_OFF,ALIGN_LEFT,knob);
        panel_text(15,y+22,1,C_WHITE,ALIGN_LEFT,label);
        panel_text(179,y+22,1,selected?colour:PANEL_OFF,ALIGN_RIGHT,mode);
        panel_text(225,y+20,2,C_WHITE,ALIGN_RIGHT,number);
        cv_rect(14,y+27,211,5,PANEL_DIM);
        cv_rect(14,y+27,(211*value+63)/127,5,colour);
        cv_rect(119,y+26,1,7,C_WHITE);
    }
    if(edit_until && edit_layer==layer && edit_parameter==edit_row){
        char value[16];
        char *end=panel_uint(value,edit_previous);
        memcpy(end," > ",3);
        *panel_uint(end+3,(lead_edit_detent(*panel_voice_edits(),edit_row)+20)*127u/40u)=0;
        panel_text(8,225,1,colour,ALIGN_LEFT,value);
    }else panel_fill_banner(8,225,ALIGN_LEFT);
    if(layer_origin[active_city][layer]!=active_city)panel_footer(225,true);
    else if(!edit_until && !fill_active && !fill_queued)panel_hint("FX MIXER   SEL ENV   REC TOOLS",PANEL_OFF);
}

static void lab_scope(uint16_t ink);
static void live_draw(uint16_t ink);

static void native_phase(uint16_t ink)
{
    /* The display reads only complete frames. Mono is vertical. */
    static int8_t x[SCOPE_N/4],y[SCOPE_N/4];
    if(scope.count==SCOPE_N){
        for(unsigned i=0;i<SCOPE_N/4;i++){
            x[i]=scope.side[i];
            y[i]=scope.mono[4*i]/256;
        }
        scope.count=0;
    }
    cv_rect(33,42,174,174,PANEL_ROW);
    cv_rect(120,44,1,170,PANEL_DIM);
    cv_rect(35,129,170,1,PANEL_DIM);
    cv_line(60,69,180,189,PANEL_DIM);
    cv_line(60,189,180,69,PANEL_DIM);
    for(unsigned i=0;i<SCOPE_N/4;i++)
        cv_rect(119+x[i]*2/3,128-y[i]*2/3,2,2,ink);
    panel_hint("MONO UP   SIDE ACROSS   OCT- BACK",PANEL_OFF);
}

static void native_controls(uint16_t ink)
{
    static const char *eq[]={"LOW","LOW MID","HIGH MID","HIGH"};
    static const char *cc[]={"CC 16","CC 17","CC 18","CC 19"};
    static const char *dyn[]={"DUCK DEPTH","ATTACK","RELEASE","LIMIT MS"};
    const volatile uint8_t *values=native_values();
    for(unsigned i=0;i<4;i++){
        int y=47+42*i;
        bool dynamics=native_row==NATIVE_DYNAMICS;
        unsigned value=dynamics?studio[dynamics_params[i]]:values[i];
        const char *label=dynamics?dyn[i]:native_row==NATIVE_MIDI?cc[i]:native_row==NATIVE_EQ?eq[i]:
                          native_row==NATIVE_FX?fx_label[i]:mix_label[i];
        char number[12];
        panel_uint(number,value);
        panel_row(y,37,false,ink);
        panel_text(14,y+16,1,C_WHITE,ALIGN_LEFT,label);
        panel_text(225,y+16,1,ink,ALIGN_RIGHT,number);
        cv_rect(14,y+23,211,5,PANEL_DIM);
        int w=211*value/(dynamics?studio_limit[dynamics_params[i]]:native_row==NATIVE_EQ?15:127);
        if(w)cv_rect(14,y+23,w,5,ink);
    }
    panel_hint(native_row==NATIVE_DYNAMICS?"KNOB1-KNOB4 EDIT   OCT- BACK":native_row==NATIVE_MIDI?"KNOB1-KNOB4 SEND CC   OCT- BACK":"SELECT LAYER  KNOB1-KNOB4  OCT- BACK",PANEL_OFF);
}

static void native_usb(uint16_t ink)
{
    static const char *const names[USB_ROUTES]={"STEREO","MONO SUM","LEFT TO BOTH","RIGHT TO BOTH","SWAP L AND R","MUTE USB"};
    const char *status="HOST IDLE";
#if defined(MDMA_TARGET) && FELUCCA_UAC
    if(uac.flowing)status=uac.r48?"48 KHZ":"44.1 KHZ";
#endif
    panel_text(12,52,1,ink,ALIGN_LEFT,"POST MASTER");
    panel_text(228,52,1,C_WHITE,ALIGN_RIGHT,status);
    for(unsigned i=0;i<USB_ROUTES;i++){
        int y=60+25*i;
        panel_row(y,23,i==usb_choice,ink);
        panel_text(14,y+15,1,i==usb_choice?ink:C_WHITE,ALIGN_LEFT,names[i]);
        if(i==usb_route)panel_text(225,y+15,1,ink,ALIGN_RIGHT,"ACTIVE");
    }
    panel_hint(usb_choice==usb_route?"SELECT ROUTE   OCT- BACK":"OCT+ APPLY   OCT- CANCEL",PANEL_OFF);
}

static void native_files(uint16_t ink)
{
    const bool recent=transfer_op && fm1_ms-transfer_at<30000;
    const bool busy=restore_pending || mdma_store_pending(&groove_store);
    const bool playing=files_playing();
    const char *status=busy?"WRITING":safe_boot?"SAFE BOOT":recent && transfer_status==1?"CHECK TRANSFER":
        !recent?"READY":transfer_op<=2?"EXPORT":transfer_op<6?"IMPORT":
        transfer_op==6?"RESTORED":"READ SAVED";
    panel_text(12,61,1,ink,ALIGN_LEFT,"CITY DESIGNER");
    panel_text(228,61,1,C_WHITE,ALIGN_RIGHT,"USB MIDI");
    panel_row(74,62,false,ink);
    panel_text(120,103,2,C_WHITE,ALIGN_CENTER,status);
    cv_rect(16,117,208,5,PANEL_DIM);
    if(recent && transfer_bytes && transfer_bytes<=GROOVE_RECORD)
        cv_rect(16,117,208*transfer_bytes/GROOVE_RECORD,5,ink);
    panel_text(120,163,1,C_WHITE,ALIGN_CENTER,playing?"LIVE EXPORT AVAILABLE":"USE CITY DESIGNER OVER USB");
    panel_text(120,184,1,PANEL_OFF,ALIGN_CENTER,playing?"STOP FOR SAVED DATA OR RESTORE":"BACK UP BEFORE RESTORING");
    panel_hint(busy?"WAIT FOR WRITE":take_active?"FINISH RECORDING":fm1_in.notes?"RELEASE KEYS":
               playing?"OCT+ STOP   OCT- BACK":"OCT- BACK",PANEL_OFF);
}

static void native_wifi(uint16_t ink)
{
    bool active=scan.state==SCAN_ACTIVE;
    bool found=scan.state==SCAN_DONE && scan.count;
    panel_text(12,60,1,ink,ALIGN_LEFT,"2.4 GHz");
    panel_text(228,60,1,PANEL_OFF,ALIGN_RIGHT,"SCAN ONLY");
    panel_row(73,74,false,ink);
    if(found){
        const struct network *ap=&scan.list[scan.index];
        char name[33]={0},channel[8]="CH ",num[10];
        for(unsigned i=0;i<ap->len;i++)
            name[i]=ap->ssid[i]>=32 && ap->ssid[i]<=126?(char)ap->ssid[i]:'?';
        name[ap->len]=0;
        for(unsigned i=0;i<ap->len;i+=16){
            char next=name[i+16];
            name[i+16]=0;
            panel_text(120,101+i*2,1,C_WHITE,ALIGN_CENTER,name+i);
            name[i+16]=next;
        }
        panel_uint(channel+3,ap->channel);
        panel_text(16,173,1,ink,ALIGN_LEFT,channel);
        char *end=panel_uint(num,scan.index+1);
        *end++='/';
        panel_uint(end,scan.count);
        panel_text(224,173,1,C_WHITE,ALIGN_RIGHT,num);
    }else{
        panel_text(120,116,1,C_WHITE,ALIGN_CENTER,active?"SCANNING":scan.state==SCAN_ERROR?"RADIO ERROR":
                   scan.state==SCAN_DONE?"NO NETWORKS":"FIND NETWORKS");
        if(active)cv_rect(16,164,208*scan.channel/13,5,ink);
    }
    if(found)panel_text(120,198,1,PANEL_OFF,ALIGN_CENTER,"SELECT NETWORK");
    panel_hint(active?"OCT- CANCEL":scan_blocked()?"BUSY   OCT- BACK":files_playing()?"OCT+ STOP   OCT- BACK":
               !quiet()?"WAIT   OCT- BACK":"OCT+ SCAN   OCT- BACK",PANEL_OFF);
}

static void panel_advanced(void)
{
    const uint16_t ink=panel_city_colour(active_city);
    static const char *names[NATIVE_COUNT]={"SCOPE","PHASE","LEVELS","MIXER","FX","EQ","MIDI CC","DYNAMICS","USB OUT","FILES","WI-FI"};
    static const char *details[NATIVE_COUNT]={"WAVE + SPECTRUM","VECTORSCOPE","SIX LAYERS","LAYER MIX","LAYER SENDS","FOUR BANDS","KNOB1-KNOB4","DUCK + LIMIT","TO COMPUTER","CITY DESIGNER","NETWORK SCAN"};
    panel_header(native_view?names[native_row]:"ADVANCED",ink);
    panel_context(native_view && native_row>=NATIVE_MIX && native_row<NATIVE_MIDI?layer_label[selected_layer]:"LIVE",ink);
    if(native_view){
        if(native_row==NATIVE_SCOPE)lab_scope(ink);
        else if(native_row==NATIVE_PHASE)native_phase(ink);
        else if(native_row==NATIVE_LEVELS)live_draw(ink);
        else if(native_row==NATIVE_USB)native_usb(ink);
        else if(native_row==NATIVE_FILES)native_files(ink);
        else if(native_row==NATIVE_WIFI)native_wifi(ink);
        else native_controls(ink);
        return;
    }
    for(unsigned i=0;i<NATIVE_COUNT;i++){
        int y=40+16*i;
        panel_row(y,15,i==native_row,ink);
        panel_text(14,y+11,1,i==native_row?ink:C_WHITE,ALIGN_LEFT,names[i]);
        panel_text(225,y+11,1,i==native_row?C_WHITE:PANEL_OFF,ALIGN_RIGHT,details[i]);
    }
    panel_hint("SELECT VIEW   OCT+ OPEN   OCT- BACK",PANEL_OFF);
}

static void panel_global(void)
{
    static const char *const names[GLO_COUNT]={
        "BPM RELEASE","CLOCK","SWING","BASS MODE","LEAD MODE","SKIN","CITY COLOR",
        "SYSTEM","GENERATE CITY","DELETE CITY","RESET CITIES","RECORD MONITOR","MIDI LEARN","ADVANCED"};
    static const char *const sources[] = {"INTERNAL","USB","TRS"};
    const uint16_t colour = panel_city_colour(active_city);
    panel_header("GLOBAL", colour);
    if (global_confirmation) {
        const bool notice = global_confirmation <= GLO_DIALOG_FACTORY;
        bool create=global_confirmation==GLO_CREATE+1u;
        bool remove=global_confirmation==GLO_DELETE+1u;
        const uint16_t accent=notice?PANEL_OFF:create?SUCCESS:ALERT;
        const char *prompt=global_confirmation==GLO_DIALOG_LIMIT?"8 CITIES MAX":
            global_confirmation==GLO_DIALOG_FACTORY?"FACTORY CITY":
            create?"ADD CITY?":remove?"DELETE CITY?":reset_all_cities?"RESET ALL CITIES?":"RESET CITY?";
        char detail[]="REMOVE 0 CUSTOM CITIES";
        const unsigned custom=city_count-FACTORY_COUNT;
        detail[7]='0'+custom;
        if(custom==1)memcpy(detail+19,"Y",2);
        panel_row(67,132,true,accent);
        panel_text(120,96,2,accent,ALIGN_CENTER,prompt);
        panel_text(120,120,1,C_WHITE,ALIGN_CENTER,notice?(global_confirmation==GLO_DIALOG_LIMIT?"DELETE A CUSTOM CITY TO MAKE ROOM":"FACTORY CITIES CANNOT BE DELETED"):
            create?"USE ONE FREE SLOT":remove || !reset_all_cities?panel_city_name(active_city):
            custom?detail:"DISCARD ALL CITY EDITS");
        if(!notice && !create)panel_text(120,140,1,PANEL_OFF,ALIGN_CENTER,remove?"REMOVE CITY AND EDITS":
            reset_all_cities?"RESTORE 3 FACTORY CITIES":"DISCARD CITY EDITS");
        if(!notice && !create && !remove && reset_all_cities && groove_save_ready)
            panel_text(120,157,1,accent,ALIGN_CENTER,autosave_suspended==AUTO_NEW_PROJECT?
                "SAVE ALL TO KEEP RESET":"AUTOSAVE AFTER 33 SECONDS OF SILENCE");
        panel_confirm(notice,accent);
        return;
    }
    char swing[6];
    char *percent = panel_uint(swing, city_swing[active_city]);
    *percent++ = '%';
    *percent = 0;
    char slots[]="0/8";
    slots[0]='0'+city_count;
    const char *palette=display_palette->name;
    char automatic[16]="DEFAULT ";
    if(!palette_override[city_pattern_bank(active_city)]){
        memcpy(automatic+8,palette,panel_text_length(palette)+1);
        palette=automatic;
    }
    const char *const values[GLO_COUNT]={
        tempo_manual[active_city]?"MANUAL":"AUTO",sources[qa_source],swing,
        city_bass_alien[active_city]?"ALIEN":"HOLD",city_lead_alien[active_city]?"ALIEN":"HOLD",
        prisma?"PRISMA":"CLASSIC",palette,"OCT+",slots,active_city<FACTORY_COUNT?"PROTECTED":panel_city_name(active_city),
        reset_all_cities?"ALL CITIES":"CURRENT CITY",record_monitor?"ON":"OFF","OCT+","OCT+"};
    /* Titles belong to the visible rows and never take a SELECT detent.
     * Six settings span at most three groups, including a clipped first group. */
    static const char *const titles[GLO_COUNT]={
        [GLO_RELEASE]="TEMPO",[GLO_BASS]="SOUND",[GLO_SKIN]="DISPLAY AND SYSTEM",
        [GLO_CREATE]="CITIES",[GLO_MONITOR]="PERFORMANCE"};
    enum { VISIBLE=6, TOP=40, PITCH=21, HEIGHT=19, HEADING=14, TRACK=VISIBLE*PITCH+3*HEADING };
    _Static_assert(TOP+TRACK<215 && GLO_COUNT>VISIBLE,"GLOBAL viewport");
    unsigned first=global_row>2?global_row-2:0;
    if(first>GLO_COUNT-VISIBLE)first=GLO_COUNT-VISIBLE;
    const bool danger=global_row==GLO_DELETE || global_row==GLO_RESET;
    char position[12];
    char *end=panel_uint(position,global_row+1);
    *end++='/';
    panel_uint(end,GLO_COUNT);
    const unsigned thumb=TRACK*VISIBLE/GLO_COUNT;
    cv_rect(235,TOP,3,TRACK,PANEL_DIM);
    cv_rect(235,TOP+first*(TRACK-thumb)/(GLO_COUNT-VISIBLE),3,thumb,colour);
    int y=TOP;
    for(unsigned i=first;i<first+VISIBLE;i++){
        if(i==first || titles[i]){
            unsigned group=i;
            while(group && !titles[group])--group;
            panel_text(11,y+10,1,colour,ALIGN_LEFT,titles[group]);
            if(i==first)panel_text(229,y+10,1,PANEL_OFF,ALIGN_RIGHT,position);
            y+=HEADING;
        }
        const bool selected=i==global_row;
        const uint16_t accent=(i==GLO_DELETE || i==GLO_RESET)?ALERT:colour;
        panel_row(y,HEIGHT,selected,accent);
        panel_text(15,y+12,1,selected?accent:C_WHITE,ALIGN_LEFT,names[i]);
        panel_text(214,y+12,1,selected?accent:PANEL_OFF,ALIGN_RIGHT,values[i]);
        if(selected && i!=GLO_CREATE && i!=GLO_DELETE && i!=GLO_SYSTEM && i!=GLO_MIDI && i!=GLO_ADVANCED){
            panel_text(204-6*panel_text_length(values[i]),y+12,1,accent,ALIGN_LEFT,"<");
            panel_text(225,y+12,1,accent,ALIGN_RIGHT,">");
        }
        y+=PITCH;
    }
    const char *hint="SELECT ROW    ALGORITHM VALUE";
    if(global_row==GLO_MONITOR)hint=record_monitor?"ALGORITHM   HEAR KEYS ON RECORD":"ALGORITHM   RECORD KEYS SILENTLY";
    if(global_row==GLO_ADVANCED)hint="OCT+ OPEN ADVANCED";
    if(global_row==GLO_MIDI)hint="OCT+ OPEN MIDI LEARN";
    if(global_row==GLO_SYSTEM)hint="OCT+ OPEN SYSTEM";
    if(global_row==GLO_CREATE)hint="OCT+ REVIEW NEW CITY";
    if(global_row==GLO_SKIN || global_row==GLO_PALETTE)hint="ALGORITHM CHANGE   RESETS ON BOOT";
    if(global_row==GLO_DELETE)hint=active_city<FACTORY_COUNT?"FACTORY CITY PROTECTED":"OCT+ REVIEW DELETION";
    if(global_row==GLO_RESET)hint="ALGORITHM SCOPE    OCT+ REVIEW";
    panel_hint(hint,danger?ALERT:PANEL_OFF);
}

static void panel_save(void)
{
    const uint16_t colour=panel_city_colour(active_city);
    const unsigned slot=RETURN_POINT_KIND;
    const bool present=point_present[slot],writable=point_available[slot];
    const char *city=panel_city_name(active_city);
    const char *backup=backup_bank<FACTORY_COUNT?lcd_cities[backup_bank]:
        backup_bank<UNKNOWN_BANK?city_recipes[backup_bank-FACTORY_COUNT].name:"SAVED CITY";
    const char *scope=save_current_city?"CURRENT CITY":"ALL CITIES";
    const char *actions[]={"SAVE","LOAD","DELETE"};
    panel_header("SAVE",colour);
    if(save_confirm || qa_save_pending){
        const bool overwrite=save_kind && (save_action || present);
        const uint16_t accent=save_confirm && overwrite?ALERT:SUCCESS;
        const char *question=save_kind?(save_action==2?"DELETE BACKUP?":
            save_action==1?"LOAD BACKUP?":present?"REPLACE BACKUP?":"CREATE BACKUP?"):
            save_current_city?"SAVE CURRENT CITY?":"SAVE ALL CITIES?";
        const char *effect=save_kind?(save_action==1?"REPLACE UNSAVED CITY EDITS":"MAIN SAVE UNCHANGED"):
            save_current_city?(autosave_suspended==AUTO_NEW_PROJECT?
                "CITY ONLY. PROJECT CHANGES UNSAVED":"OTHER EDITS UNSAVED / AUTOSAVE OFF"):
            legacy_main?"CONVERT TO MGR7 AND AUTOSAVE":
            autosave_suspended==AUTO_NEW_PROJECT?"SAVE PROJECT AND ENABLE AUTOSAVE":
            autosave_suspended?"RESUME AUTOSAVE":"KEEP AUTOSAVE ON";
        panel_row(67,132,true,accent);
        panel_text(120,94,1,C_WHITE,ALIGN_CENTER,restore_pending?"USB RESTORE":
            save_kind?(save_action?backup:city):save_current_city?city:project_mode?"ENTIRE PROJECT":"ENTIRE SET");
        panel_text(120,119,2,accent,ALIGN_CENTER,save_confirm?question:"SAVING");
        panel_text(120,144,1,C_WHITE,ALIGN_CENTER,save_confirm?effect:
            quiet()?"WRITING AND VERIFYING":"WAITING FOR SILENCE");
        if(save_confirm)panel_confirm(false,accent);
        return;
    }
    const char *action=writable?(save_kind?actions[save_action]:present?"SAVED":"EMPTY"):
        present?(save_kind?"LOAD":"READ ONLY"):point_block_reason[slot]?point_block_reason[slot]:"UNAVAILABLE";
    for(unsigned i=0;i<SAVE_ROWS;i++){
        const int y=47+54*(int)i;
        const bool selected=i==save_row;
        const uint16_t ink=selected?colour:C_WHITE;
        panel_row(y,49,selected,colour);
        panel_text(16,y+18,1,ink,ALIGN_LEFT,i?"CITY BACKUP":"MAIN SAVE");
        panel_text(222,y+18,1,selected && i && save_action==2?ALERT:ink,ALIGN_RIGHT,i?action:scope);
        panel_text(16,y+37,1,PANEL_OFF,ALIGN_LEFT,i?(present?"STORED CITY":"ONE SEPARATE COPY"):
            save_current_city?"SELECTED CITY":project_mode?"CITIES / STUDIO / TOOLS":"CITIES / MIX / PATTERNS");
        if(i?present:save_current_city)panel_text(222,y+37,1,C_WHITE,ALIGN_RIGHT,i?backup:city);
    }
    const char *mode=!groove_save_ready?"MAIN SAVE PROTECTED":
        legacy_main?"AUTOSAVE OFF. SAVE ALL FOR MGR7":
        autosave_suspended==AUTO_NEW_PROJECT?"SAVE ALL TO KEEP PROJECT CHANGES":
        autosave_suspended?"SAVE ALL TO RESUME AUTOSAVE":"AUTOSAVE AFTER 33 SECONDS OF SILENCE";
    panel_text(120,169,1,C_WHITE,ALIGN_CENTER,mode);
    const char *detail=save_kind?(save_action==2?"DELETE ONLY THE BACKUP":save_action==1?
        "RESTORE THIS CITY FROM BACKUP":present?"SAVE REPLACES THE BACKUP":"BACK UP THE CURRENT CITY"):
        save_current_city?(autosave_suspended?"OTHER CITIES STAY UNCHANGED":"ONLY THIS CITY WILL BE SAVED"):project_mode?"PROJECT MODE":"STUDIO CHANGES RESET ON POWER OFF";
    panel_text(120,187,1,PANEL_OFF,ALIGN_CENTER,detail);
    if(extra_steps() && !project_mode)panel_text(120,204,1,ALERT,ALIGN_CENTER,"RAM STEPS EXCLUDED FROM SAVE");
    if(panel_notice)panel_hint(panel_notice,colour);
    else panel_hint(save_kind && !(present && writable)?
        "OCT+ REVIEW":save_kind?"ALGORITHM ACTION    OCT+ REVIEW":legacy_main?"OCT+ REVIEW SAVE ALL":"ALGORITHM ONE / ALL   OCT+ REVIEW",colour);
}

static void panel_set_notice(const char *text)
{
    panel_notice = text;
    /* Keep flash errors and recovery warnings readable. */
    panel_notice_until = fm1_ms + 4000u;
    if (page == PAGE_SAVE) panel_dirty = true;
}

static void panel_save_complete(void)
{
    panel_notice_until=fm1_ms+1100u;
}

static unsigned panel_peak_width(unsigned layer)
{
    static const uint8_t gain[] = {5,25,16,80,30,12};
    if (!(qa_ready_mask & (1u << layer))) return 0;
    const unsigned level = panel_pcm_peaks[layer] * gain[layer] * 55u / 327680u;
    return level > 55u ? 55u : level;
}

static unsigned panel_seq_playhead(void)
{
    const unsigned pos = panel_drum_position;
    const unsigned slot = groove_edits[active_city].scene + 4u * layer_variation[active_city][0];
    if(seq_layer)return (groove_enabled&(1u<<seq_layer))?pos&15u:16u;
    return ((groove_enabled & GROOVE_DRUMS) || (preview_kit() && draft.bars<PREVIEW_WAIT)) && !seq_layer && pos >> 4 == slot ? pos & 15u : 16u;
}

static unsigned overloads;
static void meter_column(unsigned layer,int x,int y)
{
    const int h=panel_peak_width(layer)*2;
    cv_rect(x,y,20,110,PANEL_DIM);
    if(h)cv_rect(x,y+110-h,20,h,layer_ink[layer]);
    for(int k=10;k<110;k+=10)cv_rect(x,y+k,20,1,PANEL_ROW);
    const unsigned bit=1u<<layer;
    overloads&=~bit;
    if(panel_pcm_peaks[layer]>=32767 && (qa_ready_mask&bit)){
        overloads|=bit;
        cv_rect(x,y,20,12,RGB(236,49,58));
        panel_text(x+10,y+9,1,C_WHITE,ALIGN_CENTER,"!");
    }
}
static void panel_mix_page(void)
{
    panel_header(mix_calibration?"ENCODERS":"MIXER",display_palette->accent);
    panel_play_context(mix_calibration?"REC BACK":sound_bank()?"EDIT + FX":knob_bank==BANK_ENV?"EDIT+ENV":"SEL MENU");
    if(mix_calibration){
        panel_footer(51,false);
        panel_text(14,92,1,PANEL_OFF,ALIGN_LEFT,"KNOB");
        panel_text(108,92,1,PANEL_OFF,ALIGN_RIGHT,"CLICKS");
        panel_text(223,92,1,PANEL_OFF,ALIGN_RIGHT,"PEAK/SCAN");
        for(unsigned k=0;k<4;++k){
            char name[]="KNOB1",v[12],peak[12];name[4]+=(char)k;
            *panel_uint(v,knob_total[k])=0;*panel_uint(peak,knob_peak[k])=0;
            int y=114+(int)k*23;
            panel_row(y-13,20,false,layer_ink[selected_layer]);
            panel_text(14,y,1,layer_ink[selected_layer],ALIGN_LEFT,name);
            panel_text(108,y,1,C_WHITE,ALIGN_RIGHT,v);
            panel_text(223,y,1,C_WHITE,ALIGN_RIGHT,peak);
        }
        const unsigned used=mdma_audio_max_ticks;
        char load[24]="AUDIO MAX ";
        char *tail=panel_uint(load+10,used/FM1_TICKS_PER_US);
        memcpy(tail," US",4);
        panel_text(12,208,1,C_WHITE,ALIGN_LEFT,load);
        unsigned percent=used>=256u*544u?100u:used*100u/(256u*544u);
        cv_rect(132,202,96,6,PANEL_DIM);
        cv_rect(132,202,percent*96/100,6,percent>=100?RGB(255,75,85):percent>=80?scene_ink[1]:SUCCESS);
        panel_hint(quality_status(),audio_lite || drum_stride>1?layer_ink[1]:PANEL_OFF);
        return;
    }
    static const char *const tags[]={"DRUMS","BASS","PLUCK","LEAD","AMB","SPARK"};
    /* The strips show only the level meters. Volume, pan, filter and resonance are in the cards below. */
    for(unsigned strip=0;strip<6;++strip){
        unsigned l=layer_order[strip];
        int x=8+strip*37;
        if(prisma){
            soft_rect(x,58,34,141,l==selected_layer?layer_ink[l]:PANEL_ROW);
            if(l==selected_layer)soft_rect(x+1,59,32,139,PANEL_ROW);
        }else panel_box(x,58,34,141,l==selected_layer?layer_ink[l]:PANEL_DIM);
        panel_text(x+17,72,1,layer_ink[l],ALIGN_CENTER,tags[l]);
        const bool muted=!(listen_mask&(1u<<l));
        cv_rect(x+7,76,20,2,muted?ALERT:qa_ready_mask&(1u<<l)?layer_ink[l]:PANEL_DIM);
        meter_column(l,x+7,83);
        char key[3];
        panel_uint(key,strip+5u);
        if(!prisma || muted)panel_text(x+17,207,1,muted?ALERT:PANEL_OFF,ALIGN_CENTER,muted?"MUTE":key);
    }
    panel_cards();
}

/* Redraw only this narrow strip when a held note or the ARP gate changes. */
static unsigned arp_display;
static unsigned arp_activity(void)
{
    return arp_keys | (arp_note ? (arp_key_index+1u)<<16 : 0u);
}

static void panel_arp_keys(int x,int y)
{
    arp_display=arp_activity();
    const uint16_t ink=layer_ink[selected_layer];
    for(unsigned i=0;i<16;i++){
        const bool held=arp_keys&(1u<<i),playing=(arp_display>>16)==i+1;
        const int h=playing?24:held?13:4;
        cv_rect(x+14*i,y+24-h,11,h,playing?C_WHITE:held?ink:PANEL_DIM);
    }
}

static void panel_live(void)
{
    if(page==PAGE_HOME || page==PAGE_FX || (page==PAGE_STAGE && !motion_menu) || (page==PAGE_MIX && !mix_calibration)){
        const unsigned beat=panel_beat();
        if(beat!=visible_beat && (page!=PAGE_HOME || (!take_active && !panel_event))){
            visible_beat=beat;
            cv_begin(38,7,PANEL_BG);
            panel_pulse(0,0,beat);
            cv_blit(panel_pulse_x(),panel_cards_baseline()-6);
        }
    }
    if (page == PAGE_HOME || page == PAGE_FX) {
        for (unsigned i = 0; i < LAYER_COUNT; ++i) {
            const unsigned layer = layer_order[i], width = panel_peak_width(layer);
            if (width == visible_levels[layer]) continue;
            visible_levels[layer] = width;
            cv_begin(55, 6, PANEL_DIM);
            cv_rect(0,0,width,6,prisma || layer==selected_layer?layer_ink[layer]:C_WHITE);
            cv_blit(171, 50 + 25 * i);
        }
    } else if(page==PAGE_PERF && arp_display!=arp_activity()){
        cv_begin(221,24,PANEL_BG);
        panel_arp_keys(0,0);
        cv_blit(10,70);
    } else if(page==PAGE_MIX && !mix_calibration){
        for(unsigned i=0;i<6;i++){
            unsigned l=layer_order[i],width=panel_peak_width(l);
            bool clip=panel_pcm_peaks[l]>=32767 && (qa_ready_mask&(1u<<l));
            if(visible_levels[l]==width && !!(overloads&(1u<<l))==clip)continue;
            visible_levels[l]=width;
            cv_begin(20,110,PANEL_DIM);
            meter_column(l,0,0);
            cv_blit(15+i*37,83);
        }
    } else if(page==PAGE_SEQ && seq_layer && seq_layer!=4){
        const unsigned next=panel_seq_playhead();
        if(next==visible_playhead)return;
        unsigned cells[]={visible_playhead,next};
        for(unsigned k=0;k<2;k++){
            unsigned cell=cells[k];
            if(cell>=16)continue;
            cv_begin(53,2,k?C_WHITE:cell==held_seq_step?layer_ink[seq_layer]:PANEL_ROW);
            cv_blit(8+56*(cell%4),100+36*(cell/4));
        }
        visible_playhead=next;
    } else if (page == PAGE_SEQ && !seq_layer) {
        const unsigned head = panel_seq_playhead();
        if (head == visible_playhead) return;
        for (unsigned lane = 0; lane < 6; ++lane) {
            const unsigned y = 93 + 23 * lane;
            if (visible_playhead < 16u) {
                cv_begin(8, 2, PANEL_ROW);
                cv_blit(49 + 1115 * visible_playhead / 100, y);
            }
            if (head < 16u) {
                cv_begin(8, 2, layer_ink[0]);
                cv_blit(49 + 1115 * head / 100, y);
            }
        }
        visible_playhead = head;
    }
}

static void panel_performance(bool header_only)
{
    const uint16_t ink=layer_ink[selected_layer];
    panel_header("ARP",ink);
    panel_context(layer_label[selected_layer],ink);
    if(header_only)return;
    const char *state=!arp_on?"DIRECT":arp_waiting()?"MIDI WAIT":
        !panel_mix[active_city][selected_layer][MIX_VOL]?"VOLUME OFF":arp_keys?"PLAYING":"READY";
    panel_text(120,62,2,arp_on?ink:PANEL_OFF,ALIGN_CENTER,state);
    panel_arp_keys(10,70);

    static const char *const directions[]={"UP","DOWN","BOUNCE"};
    static const char *const rates[]={"1/4","1/8","1/16","1/32"};
    static const char *const labels[]={"ORDER","RATE","OCTAVES","GATE"};
    char octave[4],gate[8];
    panel_uint(octave,arp_octaves);
    memcpy(panel_uint(gate,arp_gate),"%",2);
    const char *values[]={directions[arp_direction],rates[arp_rate],octave,gate};
    for(unsigned i=0;i<4;i++){
        int x=8+114*(i%2),y=102+48*(i/2);
        if(prisma)soft_rect(x,y,110,44,PANEL_ROW);
        else cv_rect(x,y,110,44,PANEL_ROW);
        panel_text(x+55,y+13,1,ink,ALIGN_CENTER,labels[i]);
        panel_text(x+55,y+35,2,C_WHITE,ALIGN_CENTER,values[i]);
    }
    if(panel_event){
        panel_hint(panel_event,ink);
    }else if(perf_focus==PERF_FILL || fill_active || fill_queued){
        char fill[23]="DRUM FILL  ";
        char *unit=panel_uint(fill+11,fill_length);
        memcpy(unit," STEPS",7);
        if(fill_length==1)unit[5]=0;
        panel_text(120,216,1,ink,ALIGN_CENTER,fill);
        panel_text(120,232,1,C_WHITE,ALIGN_CENTER,fill_active?"PLAYING THIS BAR":
            fill_queued?"NEXT BAR    REC CANCEL":(groove_enabled&GROOVE_DRUMS)?"REC QUEUE FOR NEXT BAR":"START DRUMS FIRST");
    }else{
        panel_text(120,215,1,C_WHITE,ALIGN_CENTER,arp_on?"HOLD WHITE KEYS TO PLAY":"PLAY WHITE KEYS");
        panel_text(120,232,1,PANEL_OFF,ALIGN_CENTER,arp_on?"SEL DIRECT    REC FILL":"SEL ARP    REC FILL");
    }
}

#include "mdma_lab_lcd.c"
/* Navigation and assignment are separate from playing a chord. */
static void panel_tools(void)
{
    const uint16_t colour=layer_ink[selected_layer];
    const bool midi=page==PAGE_MIDI;
    static const char *const tools[MIX_TOOL_COUNT]={"LEVELS","SCOPE","SPACE / FX","STORE MIX A",
        "RECALL MIX A","STORE MIX B","RECALL MIX B","ENCODER TEST"};
    static const char *const targets[]={"VOLUME","PAN","FILTER","RESONANCE","REVERB","DELAY","PHASER","DRIVE"};
    panel_header(midi?"MIDI":"MIX MENU",colour);
    panel_context(midi?"LEARN":"REC BACK",PANEL_OFF);
    for(unsigned i=0;i<8;i++){
        const int y=44+21*i;
        const bool selected=i==(midi?learn_target:mix_tool);
        panel_row(y,19,selected,colour);
        panel_text(16,y+12,1,selected?colour:C_WHITE,ALIGN_LEFT,midi?targets[i]:tools[i]);
        const char *state="";
        char cc[8]="CC ";
        if(midi){
            if(learned_cc[i])panel_uint(cc+3,learned_cc[i]-1);
            state=selected && learn_armed?"WAITING":learned_cc[i]?cc:"FREE";
        }else if(i>=MIX_STORE_A && i<=MIX_RECALL_B){
            state=snapshots[(i-MIX_STORE_A)/2].ready?"STORED":"EMPTY";
        }
        panel_text(222,y+12,1,selected?colour:PANEL_OFF,ALIGN_RIGHT,state);
    }
    panel_hint(panel_event?panel_event:midi?(learn_armed?"MOVE A MIDI KNOB    OCT- CANCEL":
        "OCT+ LEARN   ENV CLEAR   OCT- BACK"):"SELECT   SEL OK   OCT- OCT+ BPM",colour);
}

#include "mdma_help.c"

static bool panel_modal(void)
{
    return qa_save_pending || (page==PAGE_SAVE && save_confirm) || (page==PAGE_GLO && global_confirmation);
}

static void draw_bank_picker(void)
{
    panel_header("KNOBS",layer_ink[selected_layer]);
    panel_context("FX HELD",PANEL_OFF);
    static const char *const hints[]={"LEVEL / PAN / FILTER","SENDS / DRIVE","FOUR BANDS",
        "INSTRUMENT","ADSR","MOD ROUTE","GLOBAL TONE","ALL 14 BANKS"};
    for(unsigned i=0;i<=BANK_COUNT;i++){
        int y=43+21*i;
        uint16_t ink=i>=BANK_COLOR?display_palette->accent:layer_ink[selected_layer];
        panel_row(y,19,i==fx_choice,ink);
        panel_text(15,y+12,1,i==fx_choice?ink:C_WHITE,ALIGN_LEFT,bank_names[i]);
        panel_text(225,y+12,1,PANEL_OFF,ALIGN_RIGHT,hints[i]);
    }
    panel_hint("TURN SELECT   RELEASE FX TO USE",C_WHITE);
}

static void panel_render(void)
{
    static unsigned last_fill, last_bpm, last_master, last_transport;
    static uint32_t full_at;
    static bool initial_draw = true, last_saving;
    if(panel_dirty)display_palette=city_palette(active_city);
    const bool show_help=glo_held && fm1_ms-glo_at>=HELP_HOLD_MS && !panel_modal();
    if(show_help!=help_visible){help_visible=show_help;panel_dirty=true;}
    if(help_visible || fx_picker){
        if(panel_dirty){
            cv_begin(240,240,PANEL_BG);
            if(fx_picker)draw_bank_picker();else panel_help();
            for(unsigned row=0;row<240;row+=40)lcd_blit(0,row,240,40,cv_px+240u*row);
            panel_dirty=false;
        }
        return;
    }
    if(panel_event && (page!=event_page || (int32_t)(fm1_ms-event_until)>=0)){
        panel_event=0;
        panel_dirty=true;
    }
    if(page==PAGE_PERF && perf_focus==PERF_FILL){
        if((int32_t)(fm1_ms-perf_until)>=0){perf_focus=PERF_PLAY;panel_dirty=true;}
    }
    if(page==PAGE_PERF && !!arp_keys!=!!(arp_display&65535u))panel_dirty=true;
    const unsigned fill = fill_active ? 2u : fill_queued ? 1u : 0u;
    const unsigned bpm = qa_source && qa_running ? qa_external_bpm : 0;
    const unsigned master = panel_master_level();
    const unsigned transport = (qa_running?2u:0u) | !!groove_enabled;
    const unsigned interval=compact_fx?125u:audio_lite?80u:40u;
    const bool live_due = fm1_ms - panel_live_at >= interval;
    if(native_open() && native_row>=NATIVE_USB && fm1_ms-full_at>=250u)panel_dirty=true;
    if(native_open() && native_row<NATIVE_MIX && fm1_ms-full_at>=interval*(native_row==NATIVE_LEVELS?1u:2u))panel_dirty=true;
    if(page==PAGE_LAB && !tool_menu && fm1_ms-full_at>=(lab_tab==LAB_LIVE?interval:lab_tab==LAB_SCOPE?interval*2:500u) &&
       (lab_tab==LAB_SCOPE || lab_tab==LAB_LIVE || lab_tab==LAB_SYSTEM))panel_dirty=true;
    if (panel_notice && !qa_save_pending && (int32_t)(fm1_ms - panel_notice_until) >= 0) {
        panel_notice = 0;
        if (page == PAGE_SAVE) panel_dirty = true;
    }
    static unsigned shown_scene,shown_mutes,shown_preview;
    const unsigned preview=preview_kit()?draft.bars:0;
    if(preview!=shown_preview){
        shown_preview=preview;
        if(page==PAGE_SEQ)panel_show();
    }
    if(shown_mutes!=drum_mutes){
        shown_mutes=drum_mutes;
        if(page==PAGE_SEQ && !seq_layer)panel_dirty=true;
    }
    if(shown_scene!=live_scene){
        shown_scene=live_scene;
        if(page==PAGE_HOME || page==PAGE_PERF)panel_dirty=true;
    }
    if(edit_until && (int32_t)(fm1_ms-edit_until)>=0){
        edit_until=0;if(page==PAGE_EDIT)panel_dirty=true;
    }
    if (fill != last_fill || bpm != last_bpm || transport != last_transport ||
        (page == PAGE_SAVE && qa_save_pending != last_saving))
        panel_dirty = true;
    if(((page==PAGE_STAGE && !map_static) || (page==PAGE_MIX && mix_calibration)) &&
       groove_enabled && fm1_ms-full_at>=(audio_lite?250u:125u))panel_dirty=true;
    if(card_updates && !panel_dirty){
        for(unsigned i=0;i<4;i++)if(card_updates&(1u<<i)){
            cv_begin(55,26,PANEL_BG);
            panel_card(i,0,0);
            cv_blit(8+i*56,210);
        }
    }
    card_updates=0;
    static const char *last_status;
    const bool refresh_header = live_due && (master!=last_master || last_status!=panel_status());
    if (!panel_dirty && !refresh_header) {
        if (live_due) {
            panel_live_at = fm1_ms;
            panel_live();
        }
        return;
    }

    const bool header_only = !panel_dirty;
    if (!initial_draw && !header_only && fm1_ms - full_at < (audio_lite?50u:25u)) return;
    initial_draw = false;
    if (!header_only) {
        full_at = fm1_ms;
    }
    panel_dirty = false;
    last_fill = fill;
    last_bpm = bpm;
    last_master = master;
    last_status=panel_status();
    last_transport = transport;
    last_saving = qa_save_pending;
    panel_live_at = fm1_ms;
    if (!header_only) {
        for (unsigned layer = 0; layer < LAYER_COUNT; ++layer)
            visible_levels[layer] = panel_peak_width(layer);
        visible_playhead = panel_seq_playhead();
        visible_beat=panel_beat();
    }

    const unsigned rows = header_only ? 38u : 240u;
    cv_begin(240, rows, PANEL_BG);
    if(!prisma)panel_box(0, 0, 240, 240, panel_city_colour(active_city));
    switch (page) {
    case PAGE_HOME: case PAGE_FX: panel_home(); break;
    case PAGE_STAGE: panel_stage(); break;
    case PAGE_MIX: panel_mix_page(); break;
    case PAGE_SEQ: panel_seq(); break;
    case PAGE_EDIT: panel_edit(); break;
    case PAGE_PERF: panel_performance(header_only); break;
    case PAGE_GLO: panel_global(); break;
    case PAGE_ADVANCED: panel_advanced(); break;
    case PAGE_SAVE: panel_save(); break;
    case PAGE_SCL: panel_scl(); break;
    case PAGE_LAB: panel_lab(); break;
    case PAGE_MIX_TOOLS: case PAGE_MIDI: panel_tools(); break;
    }
    for (unsigned row = 0; row < rows; row += 40u)
        lcd_blit(0, row, 240, rows - row < 40u ? rows - row : 40u, cv_px + 240u * row);
}
