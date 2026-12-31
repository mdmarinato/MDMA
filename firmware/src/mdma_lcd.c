/* SPDX-License-Identifier: GPL-3.0-only */
/* Native 240 × 240 rendering. All three skins consume the same panel state. */
#include "mdma_lcd_font.h"
#include "mdma_palette.h"

#define PANEL_BG C_BLACK
#define PANEL_ROW (panel_skin==SKIN_FRACTAL?RGB(28,15,59):panel_skin==SKIN_PRISMA?display_palette->row:RGB(16,16,16))
#define PANEL_DIM (panel_skin==SKIN_FRACTAL?RGB(74,48,122):panel_skin==SKIN_PRISMA?RGB(66,55,91):RGB(48,43,56))
#define PANEL_OFF RGB(204,198,221)
#define PANEL_HIT RGB(232,224,246)

static const uint8_t layer_order[] = {0,1,4,2,3,5}; /* display order, mapped to MIDI order */
#define SUCCESS RGB(255,244,74)
static const uint16_t classic_layers[]={RGB(255,220,154),RGB(194,177,245),RGB(241,163,150),
                                       RGB(247,174,219),RGB(178,173,237),RGB(233,220,234),
                                       RGB(167,221,209),RGB(201,197,239)};
static const uint16_t prisma_layers[]={RGB(255,207,80),RGB(192,143,255),RGB(255,128,119),
                                      RGB(248,126,204),RGB(165,166,255),RGB(255,244,122),
                                      RGB(118,232,212),RGB(139,213,255)};
static const uint16_t fractal_layers[]={RGB(255,246,68),RGB(189,142,255),RGB(255,135,132),
                                        RGB(247,192,251),RGB(255,204,100),RGB(164,165,255),
                                         RGB(169,246,111),RGB(103,221,255)};
#define layer_ink (panel_skin==SKIN_FRACTAL?fractal_layers:panel_skin==SKIN_PRISMA?prisma_layers:classic_layers)
static const uint16_t scene_ink[] = {RGB(255,244,74), RGB(255,196,80), RGB(255,127,138), RGB(187,155,255)};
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
static unsigned visible_levels[LAYER_COUNT+POST_COUNT], visible_playhead = 16u;
static uint32_t panel_live_at;


enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT };
#include "mdma_access.h"
#include "mdma_background.h"

static bool wallpaper_page(void)
{
    return !vocal_typing && (page==PAGE_HOME || page==PAGE_FX || page==PAGE_STAGE);
}

/* The positive/negative pair preserves text contrast and existing skin
 * geometry, including narrow live meter and transport updates. */
static void wallpaper_polarity(void)
{
    if(wallpaper_style==WALL_LIGHT && wallpaper_page())
        for(unsigned i=0;i<(unsigned)(cv_w*cv_h);i++)cv_px[i]^=0xffffu;
}

/* Preserve the canvas before cv_begin reuses it for a partial update. */
static void panel_blit(int x,int y)
{
    wallpaper_polarity();
#ifdef MDMA_TARGET
    mirror_region(x,y,cv_w,cv_h,cv_px);
#endif
    cv_blit(x,y);
}


static unsigned panel_text_length(const char *text)
{
    unsigned size = 0;
    while (text[size]) ++size;
    return size;
}

static int panel_text(int x, int baseline, unsigned scale, uint16_t colour, unsigned align, const char *text)
{
    reader_text(baseline,text);
    const unsigned length = panel_text_length(text);
    if (!length) return x;
    const int width = (int)((length * 6u - 1u) * scale);
    if (align == ALIGN_RIGHT) x -= width;
    if (align == ALIGN_CENTER) x -= width / 2;
    const int y = baseline - 7 * (int)scale + 1;
#ifdef MDMA_TEXT_BOUNDS
    MDMA_TEXT_BOUNDS(x,y,width,7*(int)scale,text);
#endif
    /* Accents can reach two rows above the glyph. Keep Reader and cursor semantics. */
    if(baseline+cv_oy<0 || y+cv_oy-2*(int)scale>=(int)cv_h)
        return x+width+(int)scale;
    for (; *text; ++text, x += 6 * (int)scale) {
        const unsigned letter = (uint8_t)*text;
        /* City names encode accents. Network names use literal ASCII. */
        const bool literal=page==PAGE_ADVANCED && advanced_detail && (advanced_row==ADV_WIFI || advanced_row==ADV_RADIO);
        static const uint8_t at[]={0x3e,0x41,0x5d,0x55,0x1e},caret[]={4,2,1,2,4},star[]={0x14,8,0x3e,8,0x14};
        const unsigned base = literal ? letter : letter == '~' || letter == '`' ? 'A' : letter == '^' ? 'O' : letter;
        const uint8_t *bits = lcd_glyphs[(base >= 32 && base <= 126 ? base : '?') - 32];
        if(literal){
            if(letter=='@')bits=at;
            if(letter=='^')bits=caret;
            if(letter=='*')bits=star;
        }
        for (unsigned column = 0; column < 5; ++column)
            for (unsigned row = 0; row < 7; ++row)
                if ((bits[column] >> row) & 1u)
                    cv_rect(x + (int)(column * scale), y + (int)(row * scale), scale, scale, colour);
        if (!literal && (letter == '@' || letter == '~' || letter == '^' || letter == '`')) {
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

/* Odd entries of Pascal’s triangle form the Sierpinski gasket. One
 * integer test per point, no texture, recursion or extra frame buffer. */
static void fractal_stamp(int x,int y,uint16_t ink)
{
    for(int row=0;row<8;row++)
        for(int col=0;col<=row;col++)
            if(!(col & (row-col)))cv_rect(x+7-row+col*2,y+2*row,1,2,ink);
}

/* Three refracted waves fill the same 15 x 16 box as the Fractal stamp.
 * Combine horizontal runs so the mark stays cheap on the LCD. */
static void prisma_stamp(int x,int y,bool selected)
{
    static const uint8_t waves[3][15]={
        {4,4,5,5,6,6,6,5,4,3,2,1,0,0,0},
        {7,7,8,8,9,9,9,8,8,7,7,6,6,6,6},
        {10,10,11,11,12,12,12,12,12,13,13,14,14,14,14}
    };
    for(unsigned ray=0;ray<3;ray++){
        const uint16_t ink=selected?C_BLACK:scene_ink[ray?ray+1:0];
        for(unsigned start=0;start<15;){
            unsigned end=start+1;
            while(end<15 && waves[ray][end]==waves[ray][start])end++;
            cv_rect(x+start,y+waves[ray][start],end-start,2,ink);
            start=end;
        }
    }
}

static void panel_row(int y, int height, bool selected, uint16_t colour)
{
#if defined(MDMA_TARGET) || defined(MDMA_ACCESS_TEST)
    reader.selected=selected;
#endif
    if(panel_skin!=SKIN_CLASSIC){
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
#if MDMA_BLE_INTEROP_LAB
    if(qa_source)return qa_running?(qa_source==1?"USB":qa_source==2?"TRS":"BLE"):"WAIT";
#else
    if(qa_source)return qa_running?(qa_source==1?"USB":"TRS"):"WAIT";
#endif
    return 0;
}

/* The transport stays in one column on every instrument page. */
static unsigned visible_beat;
static bool panel_running(void)
{
    return groove_enabled || qa_running || sample_pattern.solo;
}

static unsigned panel_beat(void)
{
    unsigned pos=panel_drum_position;
    return panel_running() && pos!=~0u ? pos&15u : 16u;
}

static void panel_pulse(int x,int y,unsigned beat)
{
    cv_rect(x,y,41,4,PANEL_BG);
    for(int i=0;i<16;i++){
        bool now=(unsigned)i==beat;
        cv_rect(x+11*(i/4)+2*(i%4),y+(now?0:2),2,now?4:2,
                now?SUCCESS:(unsigned)(i/4)==beat/4?display_palette->accent:PANEL_DIM);
    }
}

/* Classic digits occupy rows 6–19. Keep the controls within those
 * bounds both on a full screen and during a step-only DMA update. */
static int pulse_left(void){return panel_skin==SKIN_CLASSIC?148:138;}
static int pulse_top(void){return panel_skin==SKIN_CLASSIC?16:18;}

static void panel_step_update(void)
{
    unsigned next=panel_beat();
    if(next==visible_beat)return;
    visible_beat=next;
    cv_begin(41,4,PANEL_BG);
    panel_pulse(0,0,next);
    panel_blit(pulse_left(),pulse_top());
}

static bool panel_global_heading(void)
{
    if(page==PAGE_GLO || page==PAGE_MIDI)return true;
    if(page!=PAGE_ADVANCED || advanced_fx_menu)return false;
    return !advanced_detail || advanced_row==ADV_BT || advanced_row==ADV_WIFI ||
        advanced_row==ADV_RADIO || advanced_row==ADV_USB || advanced_row==ADV_DYNAMICS ||
        advanced_row==ADV_SCENES || advanced_row==ADV_MONITOR || advanced_row==ADV_BATTERY || advanced_row==ADV_FACTORY;
}

static void panel_header(const char *title, uint16_t colour)
{
    if(!cv_oy)reader_begin(title);
    /* Keep full names in Reader and the menus. Only shorten the LCD heading. */
    if(page==PAGE_ADVANCED && !advanced_fx_menu && !advanced_detail)title="ADV";
    if(page==PAGE_LAB && lab_tab==LAB_ENV && (!tool_menu || help_visible))title="ENV";
    if(!help_visible && (page==PAGE_HOME || page==PAGE_MIX || page==PAGE_STAGE ||
                         page==PAGE_ADVANCED || page==PAGE_MIDI ||
                         (page==PAGE_GLO && (global_row==GLO_MIDI || global_row==GLO_ADVANCED)))){
        reader_word(queued_city<CITY_COUNT?"Next city":"City");
        reader_word(panel_city_name(queued_city<CITY_COUNT?queued_city:active_city));
    }
    const uint16_t city = panel_city_colour(active_city);
    const unsigned bpm = qa_source && qa_running ? qa_tempo() : groove_edits[active_city].bpm;
    char tempo[12] = "BPM ";
#if MDMA_BLE_INTEROP_LAB || MDMA_USB_LEAD_LAB
    if(!bpm)memcpy(tempo+4,"--",3);
    else
#endif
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
    if(panel_skin!=SKIN_CLASSIC){
        /* Leave the step strip, city and tempo columns unobstructed. */
        int x=12+16*(int)panel_text_length(title);
        if(x+15<136){
            if(panel_skin==SKIN_FRACTAL)fractal_stamp(x,5,city);
            else prisma_stamp(x,5,false);
        }
    }
    if(panel_skin==SKIN_FRACTAL){
        cv_rect(0,4,3,18,colour);
        cv_rect(0,26,3,9,city);
    }
    if(panel_skin!=SKIN_CLASSIC)prisma_word(8,4,title,2,colour);
    else panel_text(8,19,2,colour,ALIGN_LEFT,title);
    int left=pulse_left();
    const bool classic=panel_skin==SKIN_CLASSIC;
    if(classic){
        if(panel_running()){
            for(int x=0;x<6;x++)cv_rect(left+x,6+x/2,1,7-2*(x/2),SUCCESS);
        }else{
            cv_rect(left,6,2,7,PANEL_OFF);
            cv_rect(left+5,6,2,7,PANEL_OFF);
        }
    }else if(panel_running()){
        for(int x=0;x<6;x++)cv_rect(138+x,4+x,1,11-2*x,SUCCESS);
    }else{
        cv_rect(138,5,2,9,PANEL_OFF);
        cv_rect(142,5,2,9,PANEL_OFF);
    }
    visible_beat=panel_beat();
    panel_pulse(left,pulse_top(),visible_beat);
    const char *status=panel_status();
    if(status){
        const uint16_t flag=safe_boot || (page==PAGE_SAVE && !groove_save_ready)?ALERT:scene_ink[1];
        cv_rect(left+9,classic?6:3,32,classic?9:13,flag);
        panel_text(left+25,classic?13:12,1,C_BLACK,ALIGN_CENTER,status);
    }else panel_text(classic?189:178,12,1,PANEL_OFF,ALIGN_RIGHT,"BPM");
    if(panel_skin!=SKIN_CLASSIC)prisma_word(233-16*panel_text_length(tempo+4),4,tempo+4,2,C_WHITE);
    else panel_text(232,19,2,C_WHITE,ALIGN_RIGHT,tempo+4);

    /* The whole left column is reserved for the pending destination.
     * Keep the current tempo and key until audio crosses the bar line. */
    const unsigned next=queued_city;
    if(panel_global_heading()){
        /* The visible city still supplies the accent, not the setting scope. */
        const char *name=panel_city_name(active_city);
        const int end=panel_text(8,34,1,city,ALIGN_LEFT,name);
        if(end>8)cv_rect(8,31,end-9,1,PANEL_OFF);
    }else if(next<CITY_COUNT){
        cv_rect(8,25,30,12,scene_ink[1]);
        panel_text(23,34,1,C_BLACK,ALIGN_CENTER,"NEXT");
        panel_text(43,34,1,scene_ink[1],ALIGN_LEFT,">");
        panel_text(54,34,1,C_WHITE,ALIGN_LEFT,panel_city_name(next));
    }else panel_text(8,34,1,city,ALIGN_LEFT,panel_city_name(active_city));
    panel_text(166,34,1,PANEL_OFF,ALIGN_RIGHT,key+4);
    if(panel_skin!=SKIN_CLASSIC)prisma_word(233-8*panel_text_length(master+7),26,master+7,1,C_WHITE);
    else panel_text(232,34,1,C_WHITE,ALIGN_RIGHT,master+7);
}

static void panel_context(const char *label,uint16_t colour)
{
    if(queued_city>=CITY_COUNT)panel_text(95,34,1,colour,ALIGN_CENTER,label);
}

static void panel_hint_lines(const char *text,const char *next,uint16_t ink)
{
    if(panel_skin!=SKIN_CLASSIC)soft_rect(6,215,228,20,PANEL_ROW);
    else panel_box(8,215,224,20,PANEL_DIM);
    panel_text(120,next?223:228,1,ink,ALIGN_CENTER,text);
    if(next)panel_text(120,233,1,ink,ALIGN_CENTER,next);
}

static void panel_hint(const char *text,uint16_t ink)
{
    panel_hint_lines(text,0,ink);
}

static void panel_confirm(bool notice,uint16_t accent)
{
    const int x=notice?69:15;
    panel_box(x,165,102,21,PANEL_OFF);
    panel_text(x+51,178,1,C_WHITE,ALIGN_CENTER,notice?"OCT- BACK":"OCT- CANCEL");
    if(notice)return;
    if(panel_skin!=SKIN_CLASSIC)soft_rect(123,165,102,21,accent);
    else panel_box(123,165,102,21,accent);
    panel_text(174,178,1,panel_skin!=SKIN_CLASSIC?C_BLACK:accent,ALIGN_CENTER,"OCT+ CONFIRM");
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
        x = panel_text(x, y, 1, layer_ink[selected_layer], ALIGN_LEFT, right ? " - " :  " * ");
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
    static const char *const lfo[]={"SOURCE","TARGET","DEPTH","RATE"};
    return knob_bank==BANK_SOUND?tone_labels[selected_layer][i]:knob_bank==BANK_ENV?env[i]:
        knob_bank==BANK_LFO?lfo[i]:knob_bank==BANK_COLOR?color[i]:
        knob_bank==BANK_EQ?eq[i]:knob_bank==BANK_FX?fx_label[i]:mix_label[i];
}

static void panel_card(unsigned i,int x,int y)
{
    static const char *const gestures[]={"TONE","ECHO","SPACE","DRIVE"};
    const bool live=gesture_active || live_ready;
    static const char *const sample_mix_labels[]={"LEVEL","TONE","LOW EQ","HIGH EQ"};
    const bool voice=!live && vocal_list() && !vocal_typing, clip=!live && sample_list();
    const bool session=voice || clip, tone=!session && !live && sound_bank();
    static const char *const tremolo[]={"SHAPE","PHASE","DEPTH","RATE"};
    const bool mod=session && session_mod_bank();
    const unsigned section=session && !mod?session_effect_bank():ADV_COUNT;
    const bool strip=section!=ADV_COUNT;
    const bool fx=knob_bank==BANK_FX;
    const bool eq=!live && (strip?section==ADV_EQ:clip?!mod && i>=2:!voice && knob_bank==BANK_EQ);
    const bool pan=knob_bank==BANK_MIX && i==MIX_PAN && !live;
    const bool lfo=!session && knob_bank==BANK_LFO && !live;
    const unsigned l=selected_layer;
    const uint8_t *values = fx ? panel_fx[active_city][l] : panel_mix[active_city][l];
    const uint16_t colour = live?display_palette->accent:session?layer_ink[LAYER_COUNT+(voice?POST_VOCAL:POST_SAMPLE)]:knob_bank==BANK_COLOR?layer_ink[i]:layer_ink[l];
    int strip_value=0;
    if(strip){
        unsigned old=router_extra;
        router_extra=1+(voice?POST_VOCAL:POST_SAMPLE);
        strip_value=router_value(section,i);
        router_extra=old;
    }
    const bool off=!live && (fx || (knob_bank==BANK_MIX && i==MIX_VOL)) &&
        !(strip?strip_value:values[i]);
    if(panel_skin!=SKIN_CLASSIC)soft_rect(x,y,55,26,PANEL_ROW);
    else{
        cv_rect(x,y+1,55,24,PANEL_ROW);
        panel_box(x,y+1,55,24,off?PANEL_DIM:colour);
    }
    const char *label=mod?(knob_bank==BANK_LFO?tremolo[i]:stage_label(i)):
        live?gestures[i]:strip?router_label(section,i):voice?vocal_labels[i]:clip?sample_mix_labels[i]:stage_label(i);
    panel_text(x+27,y+10,1,off?PANEL_OFF:colour,ALIGN_CENTER,label);
    reader_focus(i,true);reader_word(label);
    int amount=mod?*session_mod_value(voice?POST_VOCAL:POST_SAMPLE,i):
        live?live_gesture[i]:strip?strip_value:voice?vocal_control[i]:clip?sample_mix_value(i):
        tone?lead_edit_detent(*panel_voice_edits(),i):
        eq?(int)panel_eq[active_city][l][i]-EQ_FLAT:pan?values[i]-64:values[i];
    if(!session && !live && knob_bank==BANK_ENV){
        ModContour c=contours[l];amount=i==0?c.a:i==1?c.d:i==2?c.s:c.r;
    }else if(!session && !live && knob_bank==BANK_COLOR)amount=studio[DRUM_BODY+i];
    else if(lfo){
        ModRoute r=routes[l][lab_slot];
        if(i<2){
            reader_word(i?mod_targets[r.target]:mod_sources[r.source]);
            reader_focus(i,false);
            panel_text(x+27,y+21,1,C_WHITE,ALIGN_CENTER,i?mod_targets[r.target]:mod_sources[r.source]);
            return;
        }
        amount=i==2?r.depth:r.rate;
    }
    {
        if(off)reader_word("Off");
        else if(pan){
            reader_word(!amount?"Center":amount<0?"Left":"Right");
            if(amount)reader_number(amount<0?-amount:amount);
        }else if(lfo && i==3){
            reader_number(amount/10);reader_word("point");reader_number(amount%10);reader_word("hertz");
        }else reader_number(amount);
        reader_focus(i,false);
    }
    if(panel_skin==SKIN_CLASSIC){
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
    /* Use the full width on Prisma and Fractal. Preserve a true center detent even
     * though the negative and positive EQ ranges are asymmetric. */
    const int width=panel_skin!=SKIN_CLASSIC?46:live || lfo?19:24;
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

static int panel_cards_baseline(void)
{
    return page==PAGE_HOME || page==PAGE_FX?204:51;
}

static void panel_cards(void)
{
    const int y=panel_cards_baseline();
    if(gesture_active || live_ready){
        panel_text(8,y,1,C_WHITE,ALIGN_LEFT,gesture_active?"RELEASE FX TO END":"TURN KNOBS");
        panel_text(232,y,1,display_palette->accent,ALIGN_RIGHT,"LIVE MASTER FX");
    }else if(page==PAGE_HOME && (take_active || panel_event)){
        panel_text(120,y,1,take_active?ALERT:C_WHITE,ALIGN_CENTER,
            take_active?(record_monitor?"REC   OCT+ KEEP  OCT- CANCEL":"MONITOR OFF   OCT+ KEEP  OCT- CANCEL"):panel_event);
    }else if(vocal_list() || sample_list()){
        const bool voice=vocal_list();
        const uint16_t ink=layer_ink[LAYER_COUNT+(voice?POST_VOCAL:POST_SAMPLE)];
        panel_text(8,y,1,ink,ALIGN_LEFT,voice?"> VOCAL":"> SAMPLE");

        static const char *const slots[]={"LFO A","LFO B","LFO C","LFO D"};
        panel_text(232,y,1,ink,ALIGN_RIGHT,knob_bank==BANK_LFO?slots[lab_slot]:bank_names[knob_bank]);
    }else{
        if(knob_bank==BANK_COLOR)panel_text(8,y,1,C_WHITE,ALIGN_LEFT,"GLOBAL");
        else panel_footer(y,false);
        const char *name=bank_names[knob_bank];
        static const char *const slots[]={"LFO A","LFO B","LFO C","LFO D"};
        if(knob_bank==BANK_LFO)name=slots[lab_slot];
        panel_text(232,y,1,knob_bank==BANK_COLOR?C_WHITE:layer_ink[selected_layer],ALIGN_RIGHT,name);
    }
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
        else if(creative_deck() && !mix_calibration){
            char balance[12]="DECK BT ";
            panel_uint(balance+8,creative_deck()-1);
            panel_context(balance,ALERT);
        }else if(sample_list() && creative_state()==CREATIVE_CAPTURE)
            panel_context(creative_bar_waiting()?"WAITING":"RECORDING",ALERT);
        else panel_context(gesture_active || live_ready?"ALL LAYERS":idle,PANEL_OFF);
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

static unsigned shown_sample;
static bool shown_sample_ready,shown_sample_waiting;
static bool shown_vocal;
static bool vocal_list_active(void)
{
    return vocal_mode==VOCAL_BEAT?vocal_beat_on:vocal_active==SAY_TEXT;
}
/* All eight strips share the same coordinates on full and meter-only draws. */
enum { LIST_VU_X=171, LIST_VU_WIDTH=55 };
static int list_y(unsigned row){return 40+19*row;}

static unsigned list_layer(unsigned row)
{
    static const uint8_t post_order[]={POST_VOCAL,POST_SAMPLE};
    _Static_assert(sizeof post_order==POST_COUNT,"Add each session strip to LIST navigation");
    return row<LAYER_COUNT?layer_order[row]:LAYER_COUNT+post_order[row-LAYER_COUNT];
}
static bool list_selected(unsigned layer)
{
    return vocal_list()?layer==LAYER_COUNT+POST_VOCAL:
           sample_list()?layer==LAYER_COUNT+POST_SAMPLE:layer==selected_layer;
}
static uint16_t list_ink(unsigned layer)
{
    return layer<LAYER_COUNT+POST_COUNT?layer_ink[layer]:PANEL_OFF;
}
#include "mdma_vocal_lcd.h"
static void panel_home(void)
{
    if(vocal_typing){vocal_keyboard();return;}
    const unsigned scene=panel_scene();
    panel_header(scene_names[scene],layer_ink[0]);
    panel_play_context((vocal_list() || sample_list())?"":take_active?(take_steps?"RECORDING":"PLAY KEYS"):
        sound_bank()?"EDIT + FX":knob_bank==BANK_ENV?"EDIT+ENV":knob_bank==BANK_LFO?"ALGORITHM":"");
    shown_sample=creative_state();shown_sample_waiting=creative_bar_waiting();
    shown_sample_ready=creative_ready();
    shown_vocal=vocal_list_active();
    for (unsigned i=0;i<LIST_COUNT;++i) {
        const unsigned layer=list_layer(i);
        const int y=list_y(i);
        bool selected=list_selected(layer), on, muted;
        const char *name,*state,*mode=0;
        char v[]="V1";
        unsigned variation=0;
        if(layer<LAYER_COUNT){
            name=layer_label[layer];
            variation=layer_variation[active_city][layer];
            v[1]+=variation;
            on=qa_ready_mask&(1u<<layer);
            muted=!(listen_mask&(1u<<layer));
            state=on?"ON":"OFF";
        }else{
            bool sample=layer==LAYER_COUNT+POST_SAMPLE;
            name=sample?"SAMPLE":"VOCAL";
            muted=mdma_session_muted || !post_controls[layer-LAYER_COUNT].mix[MIX_VOL];
            on=sample?creative_playing(shown_sample):shown_vocal;
            state=sample && shown_sample==CREATIVE_CAPTURE?(shown_sample_waiting?"WAIT":"REC"):
                on && !muted && (!sample || shown_sample_ready)?"ON":"OFF";
            static const char *const vocal_list_modes[]={"PUNCH","LOOP","BEAT"};
            mode=sample?sample_playback_label():vocal_list_modes[vocal_mode];
        }
        const uint16_t accent=list_ink(layer), ink=on && !muted?C_WHITE:PANEL_OFF;
        if(panel_skin!=SKIN_CLASSIC){
            const uint16_t tint=(accent>>2)&RGB(56,60,56);
            soft_rect(6,y,228,17,on && !muted?tint:PANEL_ROW);
            if(selected)soft_rect(6,y,79,17,accent);
            if(selected){
                if(panel_skin==SKIN_FRACTAL)fractal_stamp(66,y,C_BLACK);
                else prisma_stamp(66,y,true);
            }
            prisma_word(15,y+5,name,1,selected?C_BLACK:ink);
            for(unsigned k=0;layer<LAYER_COUNT && k<8u;k++){
                const bool here=k==variation;
                cv_rect(90+4*k,y+(here?7:10),3,here?8:3,here?accent:PANEL_DIM);
            }
        }else{
            panel_row(y,17,selected,accent);
            panel_text(32,y+12,1,selected?accent:ink,ALIGN_LEFT,name);
            if(layer<LAYER_COUNT)panel_text(93,y+12,1,ink,ALIGN_LEFT,v);

        }
        char key[3];
        if(layer<LAYER_COUNT)panel_uint(key,i+5u);
        else {key[0]=layer==LAYER_COUNT+POST_SAMPLE?'S':'V';key[1]=0;}
        if(panel_skin==SKIN_CLASSIC)panel_text(20,y+12,1,accent,ALIGN_CENTER,key);
        if(mode)panel_text(88,y+12,1,selected?accent:ink,ALIGN_LEFT,mode);
        const bool show_mute=muted && !mode;
        panel_text(128,y+12,1,show_mute?ALERT:ink,ALIGN_LEFT,show_mute?"MUTE":state);
        cv_rect(LIST_VU_X,y+7,LIST_VU_WIDTH,6,PANEL_DIM);
        cv_rect(LIST_VU_X,y+7,visible_levels[layer],6,panel_skin!=SKIN_CLASSIC || selected?accent:C_WHITE);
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
    panel_hint("KNOB 1 ROOT  KNOB 2 MODE  REC TUNING",PANEL_OFF);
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

    if(editor_post){
        bool voice=editor_post==POST_VOCAL+1;
        static const char *const sample[]={"LEVEL","TONE","LOW EQ","HIGH EQ"};
        uint16_t ink=list_ink(LAYER_COUNT+editor_post-1);
        panel_header("EDIT",ink);
        panel_context(voice?"VOCAL":"SAMPLE",ink);
        for(unsigned i=0;i<4;i++){
            int y=44+42*i;
            int value=voice?vocal_control[i]:sample_mix_value(i);
            char number[8];
            if(value<0)number[0]='-';
            panel_uint(number+(value<0),value<0?-value:value);
            panel_row(y,38,i==edit_row,ink);
            char knob[]="KNOB 1";
            knob[5]+=(char)i;
            const bool eq=!voice && i>=2;
            const unsigned position=eq?value+EQ_FLAT:value;
            const unsigned limit=eq?15:127;
            reader_focus(i,true);
            panel_text(15,y+11,1,ink,ALIGN_LEFT,knob);
            panel_text(15,y+22,1,C_WHITE,ALIGN_LEFT,voice?vocal_labels[i]:sample[i]);
            panel_text(225,y+20,2,C_WHITE,ALIGN_RIGHT,number);
            cv_rect(14,y+27,211,5,PANEL_DIM);
            cv_rect(14,y+27,(211*position+limit/2)/limit,5,ink);
            if(eq)cv_rect(14+211*EQ_FLAT/15,y+26,1,7,C_WHITE);
            reader_focus(i,false);
        }
        panel_hint(voice?vocal_modes[vocal_mode]:sample_playback_label(),ink);
        return;
    }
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
        char knob[]="KNOB 1";
        knob[5]+=(char)i;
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
    else if(!edit_until && !fill_active && !fill_queued)panel_hint("FX MIXER   SEL ENVELOPE   REC TOOLS",PANEL_OFF);
}

/* Fit six rows including the clipped heading at the top. The last
 * Advanced window contains four groups, so compact just its headings. */
static void panel_settings(const char *const *names,const char *const *values,
                           const char *const *titles,unsigned row,unsigned count,
                           uint16_t colour,bool global)
{
    enum { VISIBLE=6, TOP=40, PITCH=21, HEIGHT=19, HEADING=14, TRACK=VISIBLE*PITCH+3*HEADING };
    _Static_assert(TOP+TRACK<215,"GLOBAL viewport");
    if(!count)return;
    const unsigned visible=count<VISIBLE?count:VISIBLE;
    const unsigned scroll=count-visible;
    unsigned first=row>2?row-2:0;
    if(first>scroll)first=scroll;
    unsigned headings=1;
    for(unsigned i=first+1;i<first+visible;i++)if(titles[i])++headings;
    const int heading=headings>3?3*HEADING/headings:HEADING;
    char position[12];
    char *end=panel_uint(position,row+1);
    *end++='/';
    panel_uint(end,count);
    const unsigned thumb=TRACK*visible/count;
    if(scroll){
        cv_rect(235,TOP,3,TRACK,PANEL_DIM);
        cv_rect(235,TOP+first*(TRACK-thumb)/scroll,3,thumb,colour);
    }
    int y=TOP;
    for(unsigned i=first;i<first+visible;i++){
        if(i==first || titles[i]){
            unsigned group=i;
            while(group && !titles[group])--group;
            panel_text(11,y+heading/2+3,1,colour,ALIGN_LEFT,titles[group]?titles[group]:"");
            if(i==first)panel_text(229,y+heading/2+3,1,PANEL_OFF,ALIGN_RIGHT,position);
            y+=heading;
        }
        const bool selected=i==row;
        const uint16_t accent=((global && (i==GLO_DELETE || i==GLO_RESET)) || (!global && page==PAGE_ADVANCED && !advanced_detail && advanced_menu_rows()[i]==ADV_FACTORY))?ALERT:colour;
        panel_row(y,HEIGHT,selected,accent);
        panel_text(15,y+12,1,selected?accent:C_WHITE,ALIGN_LEFT,names[i]);
#if defined(MDMA_TARGET) || defined(MDMA_ACCESS_TEST)
        /* The footer names both the key and its action on these rows. */
        if(global && (i==GLO_SYSTEM || i==GLO_LAUNCH || i==GLO_MIDI || i==GLO_ADVANCED))reader.selected=false;
#endif
        panel_text(214,y+12,1,selected?accent:PANEL_OFF,ALIGN_RIGHT,values[i]);
#if defined(MDMA_TARGET) || defined(MDMA_ACCESS_TEST)
        reader.selected=false; /* The next heading belongs to another group. */
#endif
        if(global && selected && i!=GLO_CREATE && i!=GLO_DELETE && i!=GLO_SYSTEM && i!=GLO_LAUNCH && i!=GLO_MIDI && i!=GLO_ADVANCED){
            panel_text(204-6*panel_text_length(values[i]),y+12,1,accent,ALIGN_LEFT,"<");
            panel_text(225,y+12,1,accent,ALIGN_RIGHT,">");
        }
        y+=PITCH;
    }
}

#include "mdma_advanced_lcd.h"

static void panel_global(void)
{
    static const char *const names[GLO_COUNT]={
        "CLOCK","SKIN","CITY COLOR",
        "SYSTEM","GENERATE CITY","DELETE CITY","RESET CITIES","RECORD MONITOR",
        "SCREEN SAVER","IDLE TIME","ANIMATION SPEED","COLORS","SAVER STYLE","START SAVER","WALLPAPER","SILENT STARTUP",
        "MIDI LEARN","ADVANCED"};
#if MDMA_USB_LEAD_LAB
    static const char *const sources[] = {"INTERNAL","USB","TRS","USB LEAD"};
#elif MDMA_BLE_INTEROP_LAB
    static const char *const sources[] = {"INTERNAL","USB","TRS","BLE FOLLOW","BLE LEAD"};
#else
    static const char *const sources[] = {"INTERNAL","USB","TRS"};
#endif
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
            reset_all_cities?"SET FRACTAL / CLEAR CLIP AND VOCALS":"RESTORE CITY DEFAULTS");
        if(!notice && !create && !remove && !reset_all_cities)
            panel_text(120,157,1,accent,ALIGN_CENTER,"CLEAR SESSION CLIP");
        if(!notice && !create && !remove && reset_all_cities && groove_save_ready)
            panel_text(120,157,1,accent,ALIGN_CENTER,autosave_suspended==AUTO_NEW_PROJECT?
                "SAVE ALL TO KEEP RESET":"AUTOSAVE AFTER 33 SECONDS OF SILENCE");
        panel_confirm(notice,accent);
        return;
    }
    char slots[]="0/8";
    slots[0]='0'+city_count;
    const char *palette=display_palette->name;
    char automatic[16]="DEFAULT ";
    if(!palette_override){
        memcpy(automatic+8,palette,panel_text_length(palette)+1);
        palette=automatic;
    }
    static const char *const speed[]={"SLOW","NORMAL","FAST"};
    static const char *const colors[]={"ORIGINAL","CITY","RANDOM"};
    static const char *const styles[]={"TYPE","LOGO","CUSTOM"};
    static const char *const walls[]={"DARK","LIGHT","CUSTOM"};
    char minutes[12];
    memcpy(panel_uint(minutes,idle_minutes[saver_time])," MIN",5);
    const char *const values[GLO_COUNT]={
#if MDMA_USB_LEAD_LAB
        sources[ble_clock_leader?3:qa_source],
#elif MDMA_BLE_INTEROP_LAB
        sources[ble_clock_leader?4:qa_source],
#else
        sources[qa_source],
#endif
        skin_names[panel_skin],palette,"OCT+",slots,active_city<FACTORY_COUNT?"PROTECTED":panel_city_name(active_city),
        reset_all_cities?"ALL CITIES":"CURRENT CITY",record_monitor?"ON":"OFF",
        saver_on?"ON":"OFF",minutes,speed[saver_speed],colors[saver_color],styles[saver_style],"OCT+",walls[wallpaper_style],
        silent_startup?"[X]":"[ ]",
        "OCT+","OCT+"};
    /* Titles belong to the visible rows and never take a SELECT detent.
     * Compact headings when a viewport spans more than three groups. */
    static const char *const titles[GLO_COUNT]={
        [GLO_CLOCK]="SYNC",[GLO_SKIN]="APPEARANCE",
        [GLO_SYSTEM]="DEVICE",[GLO_CREATE]="CITY ACTIONS",[GLO_MONITOR]="RECORDING",[GLO_MIDI]="SHORTCUTS",
        [GLO_SAVER]="SCREEN SAVER",[GLO_WALLPAPER]="DISPLAY AND STARTUP"};
    const bool danger=global_row==GLO_DELETE || global_row==GLO_RESET;
    panel_settings(names,values,titles,global_row,GLO_COUNT,colour,true);
    const char *const default_hint="SELECT ROW    ALGORITHM VALUE";
    const char *hint=default_hint;
    if(global_row>=GLO_SAVER && global_row<=GLO_SILENT){
        if(safe_boot)hint="SAFE BOOT    SETTINGS LOCKED";
        else if(display_error)hint="STORAGE ERROR    CHANGE TO RETRY";
        else if(display_saved!=display_options())hint="SAVES WHEN IDLE WITH RADIOS OFF";
        else if(global_row==GLO_SILENT)hint=silent_startup?"SILENT    ALGORITHM ENABLE VOICE":"SPOKEN INTRO    ALGORITHM MUTE";
        else if(global_row==GLO_DELAY)hint="ALGORITHM SET MINUTES WITHOUT INPUT";
    }
#if MDMA_NETWORK
    if((global_row==GLO_STYLE && saver_style==SAVER_CUSTOM) ||
       (global_row==GLO_WALLPAPER && wallpaper_style==WALL_CUSTOM)){
        if(!(global_row==GLO_STYLE?hub_saver_background():hub_background()) && !safe_boot && !display_error && !preferences_pending)hint="UPLOAD A CUSTOM IMAGE IN HUB";
    }
#endif
    if(global_row==GLO_LAUNCH)hint="OCT+ START    ANY CONTROL WAKE";
    if(global_row==GLO_MONITOR)hint=record_monitor?"ALGORITHM   HEAR KEYS ON RECORD":"ALGORITHM   RECORD KEYS SILENTLY";
    if(global_row==GLO_ADVANCED)hint="OCT+ OPEN ADVANCED";
    if(global_row==GLO_MIDI)hint="OCT+ ASSIGN A MIDI KNOB";
    if(global_row==GLO_SYSTEM)hint="OCT+ OPEN SYSTEM";
    if(global_row==GLO_CREATE)hint="OCT+ REVIEW NEW CITY";
    if(global_row==GLO_SKIN || global_row==GLO_PALETTE)hint="ALGORITHM CHANGE    ALL CITIES";
    if(global_row==GLO_DELETE)hint=active_city<FACTORY_COUNT?"FACTORY CITY PROTECTED":"OCT+ REVIEW DELETION";
    if(global_row==GLO_RESET)hint="ALGORITHM SCOPE    OCT+ REVIEW";
    if(global_row!=GLO_LAUNCH && global_row!=GLO_ADVANCED && global_row!=GLO_MIDI &&
       global_row!=GLO_SYSTEM && !(global_row>=GLO_CREATE && global_row<=GLO_RESET)){
        if(safe_boot)hint="SAFE BOOT    SETTINGS LOCKED";
        else if(display_error)hint="STORAGE ERROR    CHANGE TO RETRY";
        else if(preferences_pending)hint="SAVES WHEN IDLE WITH RADIOS OFF";
    }
    const char *help_tip=global_row==GLO_CLOCK && !panel_event && hint==default_hint
        ?"HOLD GLO FOR HELP":0;
    panel_hint_lines(panel_event?panel_event:hint,help_tip,danger?ALERT:PANEL_OFF);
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
            save_radio_streaming()?"PAUSE RADIO TO CONTINUE":quiet()?"WRITING AND VERIFYING":"WAITING FOR SILENCE");
        if(save_confirm){
            if(!save_kind || save_action==0)panel_text(120,210,1,ALERT,ALIGN_CENTER,"SAMPLE / VOCAL NOT SAVED");
            panel_confirm(false,accent);
            if(groove_save_ready && (groove_enabled || qa_running || vocal_active ||
                sample_pattern.solo || creative_playing(creative_state())))
                panel_hint("PLAYBACK WILL STOP",ALERT);
        }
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
    if(layer>=LAYER_COUNT){
        unsigned peak=post_peak[layer-LAYER_COUNT]*55u/16384u;
        return peak>55?55:peak;
    }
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
static bool mixer_clip(unsigned layer)
{
    return layer<LAYER_COUNT?panel_pcm_peaks[layer]>=32767 && (qa_ready_mask&(1u<<layer)):
        post_peak[layer-LAYER_COUNT]>=32767;
}
static void meter_column(unsigned layer,int x,int y)
{
    const int h=panel_peak_width(layer)*2;
    cv_rect(x,y,20,110,PANEL_DIM);
    if(h)cv_rect(x,y+110-h,20,h,layer_ink[layer]);
    for(int k=10;k<110;k+=10)cv_rect(x,y+k,20,1,PANEL_ROW);
    const unsigned bit=1u<<layer;
    overloads&=~bit;
    if(mixer_clip(layer)){
        overloads|=bit;
        cv_rect(x,y,20,12,RGB(236,49,58));
        panel_text(x+10,y+9,1,C_WHITE,ALIGN_CENTER,"!");
    }
}
static void panel_mix_page(void)
{
    panel_header(mix_calibration?"ENCODERS":"MIXER",display_palette->accent);
    panel_play_context(mix_calibration?"REC BACK":(vocal_list() || sample_list())?"SEL MENU":sound_bank()?"EDIT + FX":knob_bank==BANK_ENV?"EDIT+ENV":"SEL MENU");
    if(mix_calibration){
        panel_footer(51,false);
        panel_text(14,92,1,PANEL_OFF,ALIGN_LEFT,"KNOB");
        panel_text(108,92,1,PANEL_OFF,ALIGN_RIGHT,"CLICKS");
        panel_text(223,92,1,PANEL_OFF,ALIGN_RIGHT,"PEAK/SCAN");
        for(unsigned k=0;k<4;++k){
            char name[]="K1",v[12],peak[12];name[1]+=(char)k;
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
    static const char *const tags[]={"DRM","BAS","AMB","PLK","LEAD","SPK","VOC","SMP"};
    shown_sample=creative_state();shown_sample_waiting=creative_bar_waiting();shown_sample_ready=creative_ready();shown_vocal=vocal_list_active();
    for(unsigned strip=0;strip<LIST_COUNT;++strip){
        unsigned l=list_layer(strip);
        int x=8+strip*28;
        bool focus=list_selected(l);
        uint16_t ink=list_ink(l);
        if(panel_skin!=SKIN_CLASSIC){
            soft_rect(x,58,26,141,focus?ink:PANEL_ROW);
            if(focus)soft_rect(x+1,59,24,139,PANEL_ROW);
        }else panel_box(x,58,26,141,focus?ink:PANEL_DIM);
        panel_text(x+13,72,1,ink,ALIGN_CENTER,tags[strip]);
        bool muted=l<LAYER_COUNT?!(listen_mask&(1u<<l)):(mdma_session_muted || !post_controls[l-LAYER_COUNT].mix[MIX_VOL]);
        bool on=l<LAYER_COUNT?!!(qa_ready_mask&(1u<<l)):
            l==LAYER_COUNT+POST_VOCAL?shown_vocal:creative_playing(shown_sample);
        cv_rect(x+3,76,20,2,muted?ALERT:on?ink:PANEL_DIM);
        meter_column(l,x+3,83);
        if(muted)panel_text(x+13,207,1,ALERT,ALIGN_CENTER,"MUTE");
        else if(panel_skin==SKIN_CLASSIC && l<LAYER_COUNT){
            char key[3];panel_uint(key,strip+5u);
            panel_text(x+13,207,1,PANEL_OFF,ALIGN_CENTER,key);
        }
    }
    panel_cards();
}

/* Redraw only this narrow strip when a held note or the ARP gate changes. */
static unsigned arp_display;
static unsigned arp_activity(void)
{
    return arp_keys | ((arp_note || (arp_target && arp_keys && arp_step)) ? (arp_key_index+1u)<<16 : 0u);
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
    panel_step_update();
    if(vocal_typing)return;
    if (page == PAGE_HOME || page == PAGE_FX) {
        for (unsigned i=0;i<LIST_COUNT;++i) {
            const unsigned layer = list_layer(i), width = panel_peak_width(layer);
            if (width == visible_levels[layer]) continue;
            visible_levels[layer] = width;
            cv_begin(LIST_VU_WIDTH, 6, PANEL_DIM);
            cv_rect(0,0,width,6,panel_skin!=SKIN_CLASSIC || list_selected(layer)?list_ink(layer):C_WHITE);
            panel_blit(LIST_VU_X,list_y(i)+7);
        }
    } else if(!seq_browse && page==PAGE_VOCAL_SEQ && vocal_mode==VOCAL_BEAT && vocal_grid_at!=panel_beat()){
        cv_begin(224,23,PANEL_BG);
        vocal_grid(0,0,list_ink(LAYER_COUNT+POST_VOCAL));
        panel_blit(10,88);
    } else if(page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_RADIO){
        radio_live_meter();
    } else if(page==PAGE_PERF && arp_display!=arp_activity()){
        cv_begin(221,24,PANEL_BG);
        panel_arp_keys(0,0);
        panel_blit(10,70);
    } else if(page==PAGE_MIX && !mix_calibration){
        for(unsigned i=0;i<LIST_COUNT;i++){
            unsigned l=list_layer(i),width=panel_peak_width(l);
            bool clip=mixer_clip(l);
            if(visible_levels[l]==width && !!(overloads&(1u<<l))==clip)continue;
            visible_levels[l]=width;
            cv_begin(20,110,PANEL_DIM);
            meter_column(l,0,0);
            panel_blit(11+i*28,83);
        }
    } else if(page==PAGE_SEQ && seq_layer && seq_layer!=4){
        const unsigned next=panel_seq_playhead();
        if(next==visible_playhead)return;
        unsigned cells[]={visible_playhead,next};
        for(unsigned k=0;k<2;k++){
            unsigned cell=cells[k];
            if(cell>=16)continue;
            cv_begin(53,2,k?C_WHITE:cell==held_seq_step?layer_ink[seq_layer]:PANEL_ROW);
            panel_blit(8+56*(cell%4),100+36*(cell/4));
        }
        visible_playhead=next;
    } else if (page == PAGE_SEQ && !seq_layer) {
        const unsigned head = panel_seq_playhead();
        if (head == visible_playhead) return;
        for (unsigned lane = 0; lane < 6; ++lane) {
            const unsigned y = 93 + 23 * lane;
            if (visible_playhead < 16u) {
                cv_begin(8, 2, PANEL_ROW);
                panel_blit(49 + 1115 * visible_playhead / 100, y);
            }
            if (head < 16u) {
                cv_begin(8, 2, layer_ink[0]);
                panel_blit(49 + 1115 * head / 100, y);
            }
        }
        visible_playhead = head;
    }
}

static void panel_performance(bool header_only)
{
    const uint16_t ink=layer_ink[selected_layer];
    panel_header("ARP",ink);
    panel_context(arp_target==ARP_VOCAL?"VOCAL":arp_target==ARP_SAMPLE?"SAMPLE":layer_label[selected_layer],ink);
    if(header_only)return;
    const bool blocked=arp_target && arp_session_blocked;
    const char *state=blocked?"BLOCKED":!arp_on?"DIRECT":arp_waiting()?"MIDI WAIT":
        !arp_target && !panel_mix[active_city][selected_layer][MIX_VOL]?"VOLUME OFF":arp_keys?"PLAYING":"READY";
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
        if(panel_skin!=SKIN_CLASSIC)soft_rect(x,y,110,44,PANEL_ROW);
        else cv_rect(x,y,110,44,PANEL_ROW);
        panel_text(x+55,y+13,1,ink,ALIGN_CENTER,labels[i]);
        panel_text(x+55,y+35,2,C_WHITE,ALIGN_CENTER,values[i]);
    }
    if(panel_event){
        panel_hint(panel_event,ink);
    }else if(blocked){
        const char *reason=session_arp_block_reason(arp_target==ARP_SAMPLE);
        panel_hint(reason?reason:"SEL TO ENABLE ARP",ink);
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
    panel_header(midi?"MIDI":"MIX.MENU",colour);
    panel_context(midi?"LEARN":"OCT- BACK",PANEL_OFF);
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
            state=!snapshots[(i-MIX_STORE_A)/2].ready?"EMPTY":
                (i==MIX_STORE_A || i==MIX_STORE_B)?"REPLACE":"STORED";
        }
        panel_text(222,y+12,1,selected?colour:PANEL_OFF,ALIGN_RIGHT,state);
    }
    panel_hint(panel_event?panel_event:midi?(learn_armed?"MOVE A MIDI KNOB    OCT- CANCEL":
        "OCT+ LEARN   ENV CLEAR   OCT- BACK"):"SELECT   OCT+ OK   OCT- BACK",colour);
}

#include "mdma_help.c"

static bool panel_modal(void)
{
    return (page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_FACTORY) || qa_save_pending || (page==PAGE_SAVE && save_confirm) || (page==PAGE_GLO && global_confirmation);
}

static void draw_bank_picker(void)
{
    const bool session=vocal_list() || sample_list();
    const uint16_t focus_ink=session?list_ink(LAYER_COUNT+(vocal_list()?POST_VOCAL:POST_SAMPLE)):layer_ink[selected_layer];
    panel_header("KNOBS",focus_ink);
    panel_context("BANK PICKER",PANEL_OFF);
    static const char *const hints[]={"LEVEL / PAN / FILTER","SENDS / DRIVE","FOUR BANDS",
        "INSTRUMENT","ADSR","MOD ROUTE","GLOBAL TONE","ALL 14 BANKS"};
    for(unsigned i=0;i<=(session?BANK_LFO:BANK_COUNT);i++){
        int y=43+21*i;
        uint16_t ink=i>=BANK_COLOR?display_palette->accent:focus_ink;
        panel_row(y,19,i==fx_choice,ink);
        panel_text(15,y+12,1,i==fx_choice?ink:C_WHITE,ALIGN_LEFT,bank_names[i]);
        panel_text(225,y+12,1,PANEL_OFF,ALIGN_RIGHT,session && i==BANK_SOUND?(vocal_list()?"VOICE":"CLIP"):
            session && i==BANK_LFO?"4 LFO SLOTS":hints[i]);
    }
    panel_hint("TURN SELECT   RELEASE FX TO USE",C_WHITE);
}

static void panel_draw_page(bool header_only)
{
    if(seq_browse && (page==PAGE_VOCAL_SEQ || sample_editor())){
        bool voice=page==PAGE_VOCAL_SEQ;
        uint16_t ink=list_ink(LAYER_COUNT+(voice?POST_VOCAL:POST_SAMPLE));
        panel_header("SEQ",ink);
        panel_context(voice?"VOCAL":"SAMPLE",ink);
        panel_text(120,78,2,ink,ALIGN_CENTER,voice?vocal_modes[vocal_mode]:creative_ready()?sample_playback_label():"EMPTY");
        unsigned hits=voice?vocal_steps:sample_mask();
        for(unsigned i=0;i<16;i++)cv_rect(10+14*i,102,10,24,hits&(1u<<i)?ink:PANEL_DIM);
        panel_text(120,161,1,C_WHITE,ALIGN_CENTER,voice || creative_ready()?"SEL EDIT STEPS":"SEL OPEN CAPTURE");
        panel_hint("SELECT LAYER   ALGO MODE   SEQ BACK",PANEL_OFF);
        return;
    }
    switch (page) {
    case PAGE_HOME: case PAGE_FX: panel_home(); break;
    case PAGE_STAGE: panel_stage(); break;
    case PAGE_MIX: panel_mix_page(); break;
    case PAGE_SEQ: panel_seq(); break;
    case PAGE_VOCAL_SEQ: panel_vocal_sequence(); break;
    case PAGE_EDIT: panel_edit(); break;
    case PAGE_PERF: panel_performance(header_only); break;
    case PAGE_GLO: panel_global(); break;
    case PAGE_ADVANCED: panel_advanced(); break;
    case PAGE_SAVE: panel_save(); break;
    case PAGE_SCL: panel_scl(); break;
    case PAGE_LAB: panel_lab(); break;
    case PAGE_MIX_TOOLS: case PAGE_MIDI: panel_tools(); break;
    }
}

/* Render in native RGB565. cv_begin waits for DMA before reusing memory.
 * Later passes clip against the same logical 240x240 coordinates. */
static void panel_draw_bands(unsigned rows,bool overlay)
{
    for(unsigned y=0;y<rows;){
        cv_begin(240,rows-y,PANEL_BG);
        cv_oy=-(int)y;
#if defined(MDMA_TARGET) && MDMA_NETWORK
        if(!overlay && wallpaper_style==WALL_CUSTOM && wallpaper_page()){
            const uint8_t *image=hub_background();
            if(image)background_draw(cv_px,cv_h,image+(y/4)*BG_SIDE);
        }
#endif
        if(overlay){
            if(fx_picker)draw_bank_picker();else panel_help();
        }else{
            if(panel_skin==SKIN_CLASSIC)panel_box(0,0,240,240,panel_city_colour(active_city));
            panel_draw_page(rows<240);
        }
        cv_oy=0;
        if(!y)reader_finish();
        if(!overlay)wallpaper_polarity();
        mirror_region(0,y,240,cv_h,cv_px);
        for(unsigned row=0;row<cv_h;row+=40)
            lcd_blit(0,y+row,240,cv_h-row<40?cv_h-row:40,cv_px+240*row);
        y+=cv_h;
    }
}

static void panel_render(void)
{
    static unsigned last_fill, last_bpm, last_master, last_transport;
    static uint32_t full_at;
    static bool initial_draw = true, last_saving;
    if(panel_dirty)display_palette=city_palette(active_city);
    const bool show_help=glo_held && !glo_shortcut_used && fm1_ms-glo_at>=HELP_HOLD_MS && !panel_modal();
    if(show_help!=help_visible){help_visible=show_help;panel_dirty=true;}
    if(help_visible || fx_picker){
        if((visible_beat<16)!=panel_running())panel_dirty=true;
        if(!panel_dirty){panel_step_update();return;}
        if(panel_dirty){
            panel_draw_bands(240,true);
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
    const unsigned bpm = qa_source && qa_running ? qa_tempo() : 0;
    const unsigned master = panel_master_level();
    const unsigned transport = (qa_running?2u:0u) | !!(groove_enabled || sample_pattern.solo);
    const unsigned interval=compact_fx?125u:audio_lite?80u:40u;
    /* Wi-Fi and Radio update on state changes. Repainting even a static
     * login would tie up the LCD for about 77 ms every half second. */
    if((page==PAGE_HOME || page==PAGE_FX || (page==PAGE_STAGE && !motion_menu) || (page==PAGE_MIX && !mix_calibration)) && !vocal_typing &&
       (shown_sample!=creative_state() || shown_sample_waiting!=!!creative_bar_waiting() || shown_sample_ready!=!!creative_ready() || shown_vocal!=vocal_list_active()))panel_dirty=true;
    bool battery_view=page==PAGE_ADVANCED && advanced_detail && advanced_row==ADV_BATTERY;
    if(battery_view && battery_poll(fm1_ms))panel_dirty=true;
    bool wireless_page=advanced_detail && (advanced_row==ADV_WIFI || advanced_row==ADV_RADIO);
    if(page==PAGE_ADVANCED && !wireless_page && !battery_view && fm1_ms-full_at>=
       (advanced_detail && advanced_row==ADV_VISUAL?interval*2u:500u))panel_dirty=true;
    const bool live_due = fm1_ms - panel_live_at >= interval;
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
#if defined(MDMA_TARGET) || defined(MDMA_ACCESS_TEST)
    if(card_updates && reader.active)panel_dirty=true;
#endif
    if((vocal_list() || sample_list()) && !gesture_active && !live_ready)card_updates=0;
    if(card_updates && !panel_dirty){
        for(unsigned i=0;i<4;i++)if(card_updates&(1u<<i)){
            cv_begin(55,26,PANEL_BG);
            panel_card(i,0,0);
            panel_blit(8+i*56,210);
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
        for (unsigned layer = 0; layer < LAYER_COUNT+POST_COUNT; ++layer)
            visible_levels[layer] = panel_peak_width(layer);
        visible_playhead = panel_seq_playhead();
        visible_beat=panel_beat();
    }

    panel_draw_bands(header_only?38u:240u,false);
}
