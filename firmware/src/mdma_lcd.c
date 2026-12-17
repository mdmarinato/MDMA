/* SPDX-License-Identifier: GPL-3.0-only */
/* Native 240 × 240 rendering. Both skins consume the same panel state. */
#include "mdma_lcd_font.h"

#define PANEL_BG (prisma?RGB(9,10,22):RGB(8,8,8))
#define PANEL_ROW (prisma?RGB(24,26,46):RGB(16,16,16))
#define PANEL_DIM (prisma?RGB(55,58,78):RGB(42,42,42))
#define PANEL_OFF RGB(184,191,192)
#define PANEL_HIT RGB(218,222,231)

static const uint8_t layer_order[] = {0,1,4,2,3,5}; /* display order, mapped to MIDI order */
static const uint16_t city_ink[] = {RGB(0,255,133), RGB(255,92,116), C_WHITE};
static const uint16_t classic_layers[]={RGB(255,138,0), RGB(188,111,255), RGB(244,255,0),
                                       RGB(255,86,214), RGB(0,229,255), RGB(105,151,255)};
static const uint16_t prisma_layers[]={RGB(255,150,62),RGB(205,144,255),RGB(255,227,69),
                                      RGB(255,113,183),RGB(47,243,222),RGB(115,178,255)};
#define layer_ink (prisma?prisma_layers:classic_layers)
static const uint16_t scene_ink[] = {RGB(140,255,0), RGB(255,196,0), RGB(255,92,138), RGB(155,135,255)};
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
    const CityRecipe *recipe = city_get_recipe(city);
    return recipe ? recipe->colour : city_ink[city < FACTORY_COUNT ? city : 0];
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
        if(selected)soft_rect(7,y+1,226,height-2,PANEL_ROW);
        return;
    }
    cv_rect(8, y, 224, height, PANEL_ROW);
    if (selected) panel_box(8, y, 224, height, colour);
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

    if(prisma){prisma_title(title,colour,tempo,key,master);return;}
    cv_rect(8, 1, 224, 3, city);
    panel_text(8, 20, panel_text_length(title) > 13 ? 1 : 2, colour, ALIGN_LEFT, title);
    cv_rect(9, 25, 7, 5, city);
    cv_rect(11, 30, 3, 2, city);
    cv_pset(12, 32, city);
    cv_rect(12, 26, 2, 2, PANEL_BG);
    panel_text(21, 32, 1, city, ALIGN_LEFT, panel_city_name(active_city));
    panel_text(232, 14, 1, C_WHITE, ALIGN_RIGHT, tempo);
    panel_text(232, 25, 1, C_WHITE, ALIGN_RIGHT, key);
    panel_text(232, 36, 1, C_WHITE, ALIGN_RIGHT, master);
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
        x = panel_text(x, y, 1, layer_ink[selected_layer], ALIGN_LEFT, right ? " - " : " * ");
        panel_text(x, y, 1, panel_city_colour(origin), ALIGN_LEFT, panel_city_name(origin));
    }
}

static unsigned card_updates;
static void panel_card(unsigned i,int x,int y)
{
    const bool fx=knob_bank==BANK_FX;
    const uint8_t *values = fx ? panel_fx[active_city][selected_layer] : panel_mix[active_city][selected_layer];
    const char *const *names = fx ? fx_label : mix_label;
    const uint16_t colour = layer_ink[selected_layer];
    const bool eq=knob_bank==BANK_EQ;
    const bool off=!eq && (fx || i==MIX_VOL) && !values[i];
    if(prisma)soft_rect(x,y,53,26,PANEL_ROW);
    else{
        cv_rect(x,y+1,54,24,PANEL_ROW);
        panel_box(x,y+1,54,24,off?PANEL_DIM:colour);
    }
    if(eq){
        static const char *const bands[]={"LO","LO-MID","HI-MID","HI"};
        int db=(int)panel_eq[active_city][selected_layer][i]-EQ_FLAT;
        char value[9],*end=value;
        if(db)*end++=db<0?'-':'+';
        end=panel_uint(end,(unsigned)(db<0?-db:db));
        memcpy(end," DB",4);
        panel_text(x+27,y+11,1,colour,ALIGN_CENTER,bands[i]);
        panel_text(x+27,y+22,1,C_WHITE,ALIGN_CENTER,value);
        return;
    }
    char value[5];
    panel_uint(value,values[i]);
    panel_text(x+5,y+12,1,off?PANEL_OFF:colour,ALIGN_LEFT,names[i]);
    panel_text(x+49,y+12,1,C_WHITE,ALIGN_RIGHT,off?"OFF":value);
    if(off){cv_rect(x+5,y+17,44,3,PANEL_DIM);return;}
    const int start = fx || i == MIX_VOL ? 0 : 22;
    const int end = (44 * values[i] + 63) / 127;
    cv_rect(x + 5, y+17, 44, 3, PANEL_DIM);
    cv_rect(x + 5 + (start < end ? start : end), y+17, start < end ? end - start : start - end, 3, colour);
    if (start) cv_rect(x + 5 + start, y+16, 1, 5, PANEL_OFF);
    cv_rect(x + 5 + (end == 44 ? 43 : end), y+16, 1, 5, colour);
}
static void panel_cards(void)
{
    static const char *const bank[]={"MIX","FX","EQ"};
    panel_text(232,page==PAGE_HOME?204:51,1,layer_ink[selected_layer],ALIGN_RIGHT,bank[knob_bank]);
    for(unsigned i=0;i<4;i++)panel_card(i,8+56*i,210);
}

static void panel_fill_banner(int x, int y, unsigned align)
{
    const char *label = fill_active ? "FILL IN" : fill_queued ? "FILL NEXT" : 0;
    if (label) panel_text(x, y, 1, layer_ink[0], align, label);
}

/* Momentary solo (LFO) or mute (ENV) of the selected layer while the button is held. */
static void panel_listen_note(int y, unsigned align, int x)
{
    const unsigned all=63u, mask=listen_mask&all;
    if(mask==all)return;
    const bool solo=(mask&(mask-1u))==0u;
    panel_text(x,y,1,layer_ink[selected_layer],align,solo?"SOLO":"MUTE");
}

static void panel_home(void)
{
    const unsigned requested=groove_edits[active_city].scene;
    const unsigned scene=groove_enabled?live_scene:requested;
    const unsigned next=chain_run && chain_length?scene_chain[chain_cursor]:requested;
    const unsigned variation = layer_variation[active_city][selected_layer];
    const uint16_t selected_ink = layer_ink[selected_layer];
    panel_header(scene_names[scene], scene_ink[scene]);
    if(listen_mask!=63u)panel_listen_note(33,ALIGN_CENTER,96);
    else if(fill_active || fill_queued)panel_fill_banner(96,33,ALIGN_CENTER);
    else if(queued_city<CITY_COUNT || next!=scene || chain_run){
        panel_text(70,33,1,PANEL_OFF,ALIGN_LEFT,">");
        panel_text(78,33,1,scene_ink[next],ALIGN_LEFT,queued_city<CITY_COUNT?panel_city_name(queued_city):scene_names[next]);
    }
    for (unsigned i = 0; i < 8; ++i) {
        const int x = 8 + 28 * (int)i;
        const char numeral[] = {(char)('1' + i), 0};
        if(prisma)soft_rect(x,40,26,16,variation==i?selected_ink:PANEL_ROW);
        else cv_rect(x, 42, 26, 14, variation == i ? selected_ink : PANEL_ROW);
        panel_text(x + 13, 52, 1, variation == i ? C_BLACK : selected_ink, ALIGN_CENTER, numeral);
    }
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = layer_order[i];
        const int y = 61 + 22 * (int)i;
        const uint16_t colour = layer_ink[layer];
        const bool selected = layer == selected_layer, on = qa_ready_mask & (1u << layer);
        if(prisma){
            soft_rect(6,y,228,20,selected?RGB(47,42,67):PANEL_ROW);
            if(selected)soft_rect(6,y,66,20,colour);
            if(on)cv_rect(11,y+7,3,6,selected?C_BLACK:colour);
            prisma_word(18,y+6,layer_label[layer],1,selected?C_BLACK:on?C_WHITE:PANEL_OFF);
            for(unsigned j=0;j<8;j++){
                bool current=j==layer_variation[active_city][layer];
                soft_rect(76+11*j,y+(current?5:7),8,current?10:6,current?colour:PANEL_DIM);
            }
            cv_rect(171,y+7,55,6,PANEL_DIM);
            cv_rect(171,y+7,visible_levels[layer],6,colour);
            continue;
        }
        panel_row(y, 20, selected, colour);
        if(on)cv_rect(12,y+7,3,6,colour);
        if(selected)cv_rect(8,y+1,2,18,colour);
        panel_text(23, y + 14, 1, on || selected ? C_WHITE : PANEL_OFF, ALIGN_LEFT, layer_label[layer]);
        for (unsigned j = 0; j < 8; ++j) {
            const bool current = j == layer_variation[active_city][layer];
            cv_rect(76 + 11 * j, y + 7, 8, 6, current ? (on || selected ? colour : PANEL_OFF) : PANEL_DIM);
        }
        cv_rect(171, y + 7, 55, 6, PANEL_DIM);
        cv_rect(171, y + 7, visible_levels[layer], 6, colour);
    }
    panel_footer(204, false);
    panel_text(198,204,1,PANEL_OFF,ALIGN_RIGHT,safe_boot?"SAFE":"HOLD EDIT: HELP");
    panel_cards();
}

static void panel_circle(int x, int y, int radius, uint16_t line, uint16_t fill, int level)
{
    for (int dy = -radius; dy <= radius; ++dy)
        for (int dx = -radius; dx <= radius; ++dx) {
            const int square = dx * dx + dy * dy;
            if (square > radius * radius) continue;
            if (square >= (radius - 1) * (radius - 1)) cv_pset(x + dx, y + dy, line);
            else if (radius - dy < level) cv_pset(x + dx, y + dy, fill);
        }
}

typedef struct { int x, y, width, height; } PanelRect;

static int panel_overlap(PanelRect a, PanelRect b)
{
    const int x0 = a.x > b.x ? a.x : b.x, y0 = a.y > b.y ? a.y : b.y;
    const int x1 = a.x + a.width < b.x + b.width ? a.x + a.width : b.x + b.width;
    const int y1 = a.y + a.height < b.y + b.height ? a.y + a.height : b.y + b.height;
    return x1 > x0 && y1 > y0 ? (x1 - x0) * (y1 - y0) : 0;
}

static void panel_stage(void)
{
    static const char *const tag[] = {"DRM","BSS","PLK","LED","AMB","SPK"};
    int x[LAYER_COUNT], y[LAYER_COUNT];
    PanelRect boxes[12] = {{215,114,14,13},{123,62,13,13},{10,62,29,15},
                           {201,62,29,15},{10,184,29,15},{201,184,29,15}};
    unsigned boxes_used = 6;
    panel_header("STAGE MAP", layer_ink[selected_layer]);
    panel_footer(51,false);
    if(listen_mask==63u)panel_fill_banner(115,32,ALIGN_CENTER);
    else panel_listen_note(32,ALIGN_CENTER,115);
    cv_rect(8, 60, 224, 141, PANEL_ROW);
    panel_box(8, 60, 224, 141, RGB(40,50,60));
    cv_line(9, 130, 230, 130, RGB(85,85,85));
    cv_line(120, 61, 120, 199, RGB(85,85,85));
    panel_text(14, 73, 1, C_WHITE, ALIGN_LEFT, "HPF");
    panel_text(226, 73, 1, C_WHITE, ALIGN_RIGHT, "HPF");
    panel_text(14, 195, 1, C_WHITE, ALIGN_LEFT, "LPF");
    panel_text(226, 195, 1, C_WHITE, ALIGN_RIGHT, "LPF");
    panel_text(125, 73, 1, C_WHITE, ALIGN_LEFT, "Y");
    panel_text(227, 125, 1, C_WHITE, ALIGN_RIGHT, "X");
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = layer_order[i];
        const uint8_t *mix = panel_mix[active_city][layer];
        const uint32_t live=stage_enabled&&groove_enabled?stage_mix[layer]:pack_controls(mix);
        const int pan=(int)(live>>8&127)-64, neutral = 50 + 32 * (int)i;
        x[layer] = neutral + pan * (pan < 0 ? neutral - 39 : 225 - neutral) / 64;
        y[layer] = 130 - ((int)(live>>16&127) - 64) * 105 / 127;
    }
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = (selected_layer + i + 1) % LAYER_COUNT;
        const bool selected = layer == selected_layer, on = qa_ready_mask & (1u << layer);
        const int radius = selected ? 7 : 5;
        const int fill = on ? 2 * radius * panel_mix[active_city][layer][MIX_VOL] / 127 : 0;
        panel_circle(x[layer], y[layer], radius, on ? layer_ink[layer] : PANEL_OFF, layer_ink[layer], fill);
        if (selected) panel_circle(x[layer], y[layer], 11, layer_ink[layer], PANEL_BG, 0);
    }
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = (selected_layer + LAYER_COUNT - i) % LAYER_COUNT;
        static const int8_t offsets[][2] = {{11,-7},{-37,-7},{11,7},{-37,7},{11,-21},{-37,-21},{-13,-31},{-13,23}};
        PanelRect best = {0};
        int best_score = 100000;
        for (unsigned candidate = 0; candidate < sizeof offsets / sizeof offsets[0]; ++candidate) {
            int left = x[layer] + offsets[candidate][0], top = y[layer] + offsets[candidate][1];
            PanelRect r = {left < 11 ? 11 : left > 203 ? 203 : left,
                           top < 62 ? 62 : top > 186 ? 186 : top, 26, 13};
            int score = 0;
            for (unsigned j = 0; j < boxes_used; ++j) score += panel_overlap(r, boxes[j]);
            for (unsigned j = 0; j < LAYER_COUNT; ++j)
                score += panel_overlap(r, (PanelRect){x[j]-6,y[j]-6,13,13});
            if (score < best_score) { best_score = score; best = r; }
        }
        boxes[boxes_used++] = best;
        cv_rect(best.x, best.y, best.width, best.height, PANEL_BG);
        const bool selected = layer == selected_layer;
        if (selected) panel_box(best.x, best.y, best.width, best.height, layer_ink[layer]);
        panel_text(best.x + 4, best.y + 10, 1, selected ? layer_ink[layer] : C_WHITE, ALIGN_LEFT, tag[layer]);
    }
    panel_cards();
}

static void panel_variation_pixels(int x, int y, unsigned variation, uint16_t colour)
{
    for (unsigned i = 0; i < 8; ++i)
        cv_rect(x + 6 * i, y, 4, 4, i == variation ? colour : PANEL_DIM);
}

static void panel_seq(void)
{
    const GrooveEdit *edit = &groove_edits[active_city];
    const unsigned variation = layer_variation[active_city][seq_layer];
    const unsigned origin = layer_origin[active_city][seq_layer];
    const uint16_t colour = layer_ink[seq_layer];
    panel_header(scene_names[edit->scene], scene_ink[edit->scene]);
    panel_variation_pixels(8, 64, variation, colour);
    char context[18] = "> V1";
    context[3] = (char)('1' + variation);
    memcpy(context + 4, " / ", 3);
    memcpy(context + 7, layer_label[seq_layer], panel_text_length(layer_label[seq_layer]) + 1);
    panel_text(62, 68, 1, C_WHITE, ALIGN_LEFT, context);
    if(live_expand)panel_text(171,68,1,layer_ink[0],ALIGN_LEFT,"RAM+");
    if(seq_layer==4){
        panel_text(120,133,2,colour,ALIGN_CENTER,"DRONE");
        panel_text(120,155,1,PANEL_OFF,ALIGN_CENTER,"PLAY WHITE KEYS");
        return;
    }
    if(seq_layer){
        for(unsigned i=0;i<16;i++){
            int x=8+56*(i%4), y=78+32*(i/4);
            int note=melody_value(active_city,seq_layer,variation,i);
            bool held=held_seq_step==i;
            char digits[6],index[6];
            *panel_uint(digits,note>0?note:0)=0;
            *panel_uint(index,i+1)=0;
            cv_rect(x,y,53,29,held?colour:PANEL_ROW);
            panel_text(x+4,y+10,1,held?C_BLACK:PANEL_OFF,ALIGN_LEFT,index);
            panel_text(x+26,y+23,1,held?C_BLACK:note?colour:PANEL_OFF,ALIGN_CENTER,
                       note>0?digits:note==STEP_TIE?"TIE":note==STEP_REST?"REST":"AUTO");
            if(visible_playhead==i)cv_rect(x,y+27,53,2,C_WHITE);
        }
        panel_text(120,224,1,colour,ALIGN_CENTER,shape_full?"STEP MEMORY FULL":held_seq_step<16?"K1 NOTE  K2 MODE  K3 OCT  K4 RESET":"HOLD A WHITE KEY TO EDIT");
        return;
    }

    panel_fill_banner(232, 68, ALIGN_RIGHT);
    const unsigned slot = edit->scene + 4u * variation;
    const GroovePattern *groove = &groove_patterns[city_pattern_bank(origin)][edit->scene][variation];
    for (unsigned lane = 0; lane < 6; ++lane) {
        const uint16_t mask = groove->hit[lane] ^ (draft_matches(active_city,slot)?draft.mask[lane]:drum_edit_mask(active_city,lane,slot));
        const int y = 78 + 23 * lane;
        panel_row(y, 21, lane == drum_lane, colour);
        const bool muted=drum_muted(lane);
        uint16_t lane_ink=prisma?layer_ink[layer_order[lane]]:PANEL_HIT;
        if(muted){
            cv_line(9,y+8,13,y+12,C_WHITE);cv_line(9,y+12,13,y+8,C_WHITE);
        }
        panel_text(17,y+13,1,muted?PANEL_OFF:lane_ink,ALIGN_LEFT,drum_names[lane]);
        for(unsigned step=0;step<16;++step){
            int x=49+1115*step/100;
            bool hit=mask&(1u<<step);
            if(hit && muted)panel_box(x,y+4,8,10,PANEL_OFF);
            else if(prisma)soft_rect(x,y+4,8,10,hit?lane_ink:step%4?PANEL_DIM:RGB(78,83,107));
            else cv_rect(x,y+4,8,10,hit?PANEL_HIT:PANEL_DIM);
        }
        if (visible_playhead < 16u)
            cv_rect(49 + 1115 * visible_playhead / 100, y + 15, 8, 2, colour);
    }
    if(held_seq_step<16){
        static const char *const names[][4]={{"VEL","TIME","ATK","REL"},{"HIT %","EVERY","REPEAT","TONE"},{"FLT","RES","REV","DLY"}};
        unsigned s=held_seq_slot,l=held_seq_lane,t=held_seq_step;
        unsigned key=step_bank==1?rule_key(active_city,s,l,t):step_bank?lock_key(active_city,s,t):step_key(active_city,s,l,t);
        int idx=shape_index(key);
        for(unsigned k=0;k<4;++k){
            int x=35+56*(int)k,y=220;
            panel_text(x,y,1,colour,ALIGN_CENTER,names[step_bank][k]);
            int n=idx<0?0:step_shapes[idx].value[k];
            if(!step_bank)n=50+5*n;
            else if(step_bank==1)n+=k==0?100:k<3?1:0;
            char v[8];v[0]='-';*panel_uint(v+(n<0),n<0?-n:n)=0;
            panel_text(x,y+13,1,C_WHITE,ALIGN_CENTER,v);
        }
        if(shape_full)panel_text(120,52,1,C_WHITE,ALIGN_CENTER,"STEP MEMORY FULL");
    }else if(draft_matches(active_city,slot))
        panel_text(120,230,1,colour,ALIGN_CENTER,draft.preview?"DRAFT PREVIEW":"DRAFT READY");
    else panel_text(120,230,1,colour,ALIGN_CENTER,shape_full?"STEP MEMORY FULL":drum_solo?"5-10 SOLO   11 ALL ON":
        step_bank==1?"RULES    5-10 MUTE   11 ALL":step_bank==2?"LOCKS    5-10 MUTE   11 ALL":"SHAPE    5-10 MUTE   11 ALL");
}

static void panel_scl(void)
{
    static const unsigned scale_mask[2] = {
        (1u<<0)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10),
        (1u<<0)|(1u<<2)|(1u<<4)|(1u<<5)|(1u<<7)|(1u<<9)|(1u<<11)
    };
    const unsigned root = city_tonic[active_city], major = city_major[active_city];
    const uint16_t colour = panel_city_colour(active_city);
    panel_header("ROOT NOTE", colour);
    char heading[20];
    const unsigned prefix = panel_text_length(note_names[root]);
    memcpy(heading, note_names[root], prefix);
    memcpy(heading + prefix, major ? " NATURAL MAJOR" : " NATURAL MINOR", 15);
    panel_row(57,36,false,colour);
    panel_text(16,72,1,PANEL_OFF,ALIGN_LEFT,"K1  ROOT");
    panel_text(16,86,1,C_WHITE,ALIGN_LEFT,"SELECT");
    panel_text(224,72,1,PANEL_OFF,ALIGN_RIGHT,"K2  SCALE");
    panel_text(224,86,1,C_WHITE,ALIGN_RIGHT,"ALGORITHM");
    panel_text(120,124,2,colour,ALIGN_CENTER,heading);
    panel_text(120,220,1,PANEL_OFF,ALIGN_CENTER,"WHITE KEYS 1-12 SET ROOT");
    for (unsigned i = 0; i < 12; ++i) {
        const int x = 9 + 224 * i / 12;
        const bool in_scale = scale_mask[major] & (1u << ((i + 12u - root) % 12u));
        cv_rect(x, 140, 16, 26, i == root ? C_WHITE : in_scale ? colour : PANEL_DIM);
        panel_text(x + 8, 181, 1, i == root ? C_WHITE : PANEL_OFF, ALIGN_CENTER, note_names[i]);
    }
}

static void panel_edit(void)
{
    const unsigned layer = selected_layer;
    const uint16_t colour = layer_ink[layer];

    char title[18] = "EDIT > ";
    memcpy(title + 7, layer_label[layer], panel_text_length(layer_label[layer]) + 1u);
    panel_header(title, colour);
    const unsigned count = panel_edit_count(layer);
    if (!count) {
        panel_row(60, 32, false, colour);
        panel_text(14, 80, 1, PANEL_OFF, ALIGN_LEFT, "USE HOME FOR MIX CONTROLS");
    }
    panel_text(14,48,1,PANEL_OFF,ALIGN_LEFT,"KNOB");
    panel_text(174,48,1,PANEL_OFF,ALIGN_RIGHT,"MODE");
    panel_text(225,48,1,PANEL_OFF,ALIGN_RIGHT,"VALUE");
    for (unsigned i = 0; i < count; ++i) {
        const int y = 54 + 38 * (int)i;
        const bool selected = i == edit_row;
        static const char *const names[6][4]={
            {"TONE","DECAY","PUNCH","DRIVE"},{"CUTOFF","RES","ENV AMT","ENV DECAY"},
            {"CUTOFF","RES","DECAY","DETUNE"},{"CUTOFF","RES","GLIDE","GHOST RATE"},
            {"CUTOFF","MIST","DRIFT","FADE"},{"CUTOFF","RES","DECAY","SWEEP"}
        };
        static const char *const types[6][4][2]={
            {{"SHELF","TILT"},{"NATURAL","GATED"},{"BODY","CLICK"},{"SOFT CLIP","HARD CLIP"}},
            {{"LOW PASS","BAND PASS"},{"CLASSIC","SOFT"},{"RISE","DIP"},{"NATURAL","SHORT"}},
            {{"LOW PASS","BAND PASS"},{"CLASSIC","SOFT"},{"NATURAL","SHORT"},{"NARROW","WIDE"}},
            {{"LOW PASS","BAND PASS"},{"CLASSIC","SOFT"},{"SMOOTH","LINEAR"},{"FREE","SYNC"}},
            {{"LOW PASS","HIGH PASS"},{"STEADY","BREATH"},{"SINE","TRIANGLE"},{"SLOW","QUICK"}},
            {{"LOW PASS","BAND PASS"},{"CLASSIC","SOFT"},{"NATURAL","SHORT"},{"RISE","FALL"}}
        };
        const uint32_t packed=*panel_voice_edits();
        const char *label=names[layer][i], *mode=types[layer][i][(packed>>(24u+i))&1u];
        if(layer==3 && i==LEAD_EDIT_RATE && city_ghost_grid[active_city] && !(packed&(1u<<(24+i))))mode="GRID";
        const unsigned value=(unsigned)(lead_edit_detent(packed,i)+20)*127u/40u;
        panel_row(y, 32, selected, colour);
        const char key[]={'K',(char)('1'+i),0};
        char number[5];
        panel_uint(number,value);
        panel_text(14,y+16,1,colour,ALIGN_LEFT,key);
        if(prisma)prisma_word(34,y+8,label,1,selected?colour:C_WHITE);
        else panel_text(34,y+16,1,selected?colour:C_WHITE,ALIGN_LEFT,label);
        panel_text(174,y+16,1,selected?colour:PANEL_OFF,ALIGN_RIGHT,mode);
        panel_text(225,y+21,2,C_WHITE,ALIGN_RIGHT,number);
        cv_rect(14,y+23,160,3,PANEL_DIM);
        cv_rect(14,y+23,(160*value+63)/127,3,colour);
        cv_rect(94,y+22,1,5,C_WHITE);
    }
    if(edit_until && edit_layer==layer && edit_parameter==edit_row){
        char value[16];
        char *end=panel_uint(value,edit_previous);
        memcpy(end," > ",3);
        *panel_uint(end+3,(lead_edit_detent(*panel_voice_edits(),edit_row)+20)*127u/40u)=0;
        panel_text(8,223,1,colour,ALIGN_LEFT,value);
    }else if (fill_active) panel_fill_banner(8, 220, ALIGN_LEFT);
    else panel_text(8,220,1,PANEL_OFF,ALIGN_LEFT,"OCT +/- LAYER");
    panel_footer(220, true);
    panel_text(120,235,1,PANEL_OFF,ALIGN_CENTER,"SELECT ROW   ALG MODE   REC MATRIX");
}

static void panel_global(void)
{
    static const char *const names[] = {"BPM RELEASE","SWING EVERYTHING","BASS MODE","LEAD MODE",
        "GENERATE RANDOM CITY","DELETE CURRENT CITY","FACTORY RESET","CLOCK"};
    static const char *const sources[] = {"INTERNAL","USB","TRS"};
    const uint16_t colour = panel_city_colour(active_city);
    panel_header("GLOBAL", colour);
    if (global_confirmation) {
        const bool notice = global_confirmation <= GLO_DIALOG_FACTORY;
        const char *prompt = global_confirmation == GLO_DIALOG_LIMIT ? "8 CITIES MAX" :
            global_confirmation == GLO_DIALOG_FACTORY ? "CANNOT DELETE FACTORY CITY" :
            global_confirmation == GLO_CREATE + 1u ? "GENERATE RANDOM CITY?" :
            global_confirmation == GLO_DELETE + 1u ? "DELETE CURRENT CITY?" :
            reset_all_cities ? "RESET ALL CITIES?" : "RESET CURRENT CITY?";
        panel_row(82, 104, true, colour);
        if(!notice)panel_text(120,102,1,C_WHITE,ALIGN_CENTER,"GLOBAL");
        panel_text(120, 124, 1, colour, ALIGN_CENTER, prompt);
        if (global_confirmation == GLO_DELETE + 1u)
            panel_text(120, 144, 1, C_WHITE, ALIGN_CENTER, panel_city_name(active_city));
        if (global_confirmation == GLO_DIALOG_LIMIT)
            panel_text(120, 144, 1, C_WHITE, ALIGN_CENTER, "DELETE ONE TO GENERATE");
        panel_text(120, 164, 1, C_WHITE, ALIGN_CENTER, notice ? "OCT- BACK" : "OCT+ CONFIRM * OCT- CANCEL");
        return;
    }
    char swing[6];
    char *percent = panel_uint(swing, city_swing[active_city]);
    *percent++ = '%';
    *percent = 0;
    const char *const values[] = {tempo_manual[active_city] ? "MANUAL" : "AUTO", swing,
        city_bass_alien[active_city] ? "ALIEN" : "HOLD", city_lead_alien[active_city] ? "ALIEN" : "HOLD",
        "", "", reset_all_cities ? "ALL CITIES" : "CURRENT CITY", sources[qa_source]};
    for (unsigned i = 0; i < GLO_COUNT; ++i) {
        const int y = 46 + 23 * (int)i;
        const bool selected = global_row == i;
        panel_row(y, 20, selected, colour);
        if (selected) panel_text(14, y + 14, 1, colour, ALIGN_LEFT, ">");
        panel_text(24, y + 14, 1, selected ? colour : C_WHITE, ALIGN_LEFT, names[i]);
        panel_text(226, y + 14, 1, selected ? colour : PANEL_OFF, ALIGN_RIGHT, values[i]);
    }
    const bool action=global_row==GLO_CREATE || global_row==GLO_DELETE || global_row==GLO_RESET;
    panel_text(120,237,1,PANEL_OFF,ALIGN_CENTER,global_row==GLO_RESET?"ALG SCOPE    OCT+ REVIEW":action?"SELECT ROW    OCT+ REVIEW":"SELECT ROW    ALGORITHM CHANGE");
}

static void panel_save(void)
{
    const uint16_t colour = panel_city_colour(active_city);
    const char *city_target=reset_target<city_count?panel_city_name(reset_target):"ALL CITIES";
    panel_header("SAVE", colour);
    if (save_confirm || qa_save_pending) {
        panel_row(82, 104, true, colour);
        if(!save_kind && save_row==SAVE_MAIN)
            panel_text(120,102,1,C_WHITE,ALIGN_CENTER,restore_pending?"USB RESTORE":save_current_city?panel_city_name(active_city):"ALL CITY SLOTS");
        panel_text(120, 124, 1, colour, ALIGN_CENTER, save_confirm ? (save_row==SAVE_RESET_CITY?"RESET?":save_kind?(save_action==1?"LOAD POINT?":save_action==2?"DELETE POINT?":"SAVE POINT?"):save_current_city?"SAVE CURRENT CITY?":"SAVE ALL CITIES?") : "SAVING");
        panel_text(120, 144, 1, C_WHITE, ALIGN_CENTER, save_confirm ? (save_row==SAVE_RESET_CITY?city_target:save_kind?"RETURN POINT":"SAVE TO DEVICE") : quiet()?"WRITING AND VERIFYING":"WAITING FOR SILENCE");
        if (save_confirm) panel_text(120, 164, 1, C_WHITE, ALIGN_CENTER, "OCT+ CONFIRM * OCT- CANCEL");
    } else {
        static const char *const rows[]={"SAVE TO DEVICE","POINT","DELETE POINT"};
        static const char *const actions[]={"SAVE","LOAD","DELETE"};
        for(unsigned i=0;i<SAVE_ROWS;++i){
            int y=52+33*(int)i;
            panel_row(y,28,i==save_row,colour);
            if(i==save_row)panel_text(14,y+17,1,colour,ALIGN_LEFT,">");
            panel_text(24,y+17,1,i==save_row?colour:C_WHITE,ALIGN_LEFT,rows[i]);
            panel_text(226,y+17,1,i==save_row?colour:PANEL_OFF,ALIGN_RIGHT,i==SAVE_RESET_CITY?city_target:!i?(save_current_city?"CURRENT CITY":"ALL CITIES"):
                !point_available[RETURN_POINT_KIND]?(point_present[RETURN_POINT_KIND]?(i==SAVE_POINT && i==save_row?"LOAD":"READ ONLY"):
                    point_block_reason[RETURN_POINT_KIND]?point_block_reason[RETURN_POINT_KIND]:"FLASH OFFLINE"):i==SAVE_POINT && i==save_row?actions[save_action]:point_present[RETURN_POINT_KIND]?"SAVED":"EMPTY");
        }
        panel_text(120,164,1,C_WHITE,ALIGN_CENTER,save_row==SAVE_MAIN?"ALGORITHM  CHANGE SCOPE":
            save_row==SAVE_POINT && point_present[RETURN_POINT_KIND] && point_available[RETURN_POINT_KIND]?"ALGORITHM  SAVE / LOAD":"SELECT  CHOOSE ROW");
        panel_text(120,178,1,colour,ALIGN_CENTER,"OCT+  REVIEW");
    }
    if(!qa_save_pending && !save_confirm && autosave_suspended)
        panel_text(120,192,1,PANEL_OFF,ALIGN_CENTER,"AUTO PAUSED / SAVE ALL TO RESUME");
    if(extra_steps())panel_text(120,206,1,layer_ink[0],ALIGN_CENTER,"RAM STEPS EXCLUDED FROM SAVE");
    if(panel_notice && !save_confirm)panel_text(120,220,1,colour,ALIGN_CENTER,panel_notice);
}

static void panel_set_notice(const char *text)
{
    panel_notice = text;
    panel_notice_until = fm1_ms + 4000;
    if (page == PAGE_SAVE) panel_dirty = true;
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
    return (groove_enabled & GROOVE_DRUMS) && !seq_layer && pos >> 4 == slot ? pos & 15u : 16u;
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
    panel_header(mix_calibration?"ENCODERS":"MIXER",layer_ink[selected_layer]);
    panel_footer(51,false);
    if(listen_mask==63u)panel_fill_banner(115,32,ALIGN_CENTER);
    else panel_listen_note(32,ALIGN_CENTER,115);
    if(mix_calibration){
        panel_text(12,72,1,C_WHITE,ALIGN_LEFT,"TURN EACH KNOB ONE REVOLUTION");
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
        cv_rect(132,202,percent*96/100,6,percent>=100?RGB(255,75,85):percent>=80?scene_ink[1]:city_ink[0]);
        panel_text(12,222,1,audio_lite?layer_ink[1]:PANEL_OFF,ALIGN_LEFT,phase_relief?"LOAD GUARD: SHELF / DRY PHS":compact_fx?"LOAD GUARD: 11K + FX LITE":drum_stride==4?"LOAD GUARD: DRUMS 11K":drum_stride==2?"LOAD GUARD: DRUMS 22K":audio_lite?"LOAD GUARD: REVERB OFF":"LOAD GUARD: OFF");
        panel_text(12,234,1,PANEL_OFF,ALIGN_LEFT,"REC: BACK");return;
    }
    static const char *const tags[]={"DRM","BSS","PLK","LED","AMB","SPK"};
    /* The strips show only the level meters. Volume, pan, filter and resonance are in the cards below. */
    for(unsigned strip=0;strip<6;++strip){
        unsigned l=layer_order[strip];
        int x=8+strip*37;
        if(prisma){
            soft_rect(x,58,34,141,l==selected_layer?layer_ink[l]:PANEL_ROW);
            if(l==selected_layer)soft_rect(x+1,59,32,139,PANEL_ROW);
        }else panel_box(x,58,34,141,l==selected_layer?layer_ink[l]:PANEL_DIM);
        panel_text(x+17,72,1,layer_ink[l],ALIGN_CENTER,tags[l]);
        cv_rect(x+7,76,20,2,qa_ready_mask&(1u<<l)?layer_ink[l]:PANEL_DIM);
        meter_column(l,x+7,83);
    }
    panel_cards();
}

static void panel_live(void)
{
    if (page == PAGE_HOME || page == PAGE_FX) {
        for (unsigned i = 0; i < LAYER_COUNT; ++i) {
            const unsigned layer = layer_order[i], width = panel_peak_width(layer);
            if (width == visible_levels[layer]) continue;
            visible_levels[layer] = width;
            cv_begin(55, 6, PANEL_DIM);
            cv_rect(0, 0, width, 6, layer_ink[layer]);
            cv_blit(171, 68 + 22 * i);
        }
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
            cv_blit(8+56*(cell%4),105+32*(cell/4));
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

static void panel_performance(void)
{
    const uint16_t ink=layer_ink[selected_layer];
    panel_header(arp_on?"ARP ON":"ARP OFF",ink);
    static const char *const directions[]={"UP","DOWN","BOUNCE"};
    static const char *const rates[]={"1/4","1/8","1/16","1/32"};
    char octave[]="1",gate[8],fill[12]="FILL ";
    octave[0]+=arp_octaves-1;
    memcpy(panel_uint(gate,arp_gate),"%",2);
    panel_uint(fill+5,fill_length);
    const char *values[]={directions[arp_direction],rates[arp_rate],octave,gate};

    panel_footer(49,false);
    panel_text(232,49,1,PANEL_OFF,ALIGN_RIGHT,"PRESETS: SOUND");
    if(prisma)soft_rect(8,56,224,40,ink);
    else cv_rect(8,56,224,40,ink);
    const char *action = !arp_on ? "PLAY DIRECT" :
        arp_waiting() ? "WAIT FOR MIDI" : "HOLD WHITE KEYS";
    panel_text(120,75,2,C_BLACK,ALIGN_CENTER,action);
    panel_text(16,89,1,C_BLACK,ALIGN_LEFT,arp_on?"LAST BLACK: OFF":"LAST BLACK: ON");
    panel_text(224,89,1,C_BLACK,ALIGN_RIGHT,"ARP: EXIT");

    static const char *const meanings[]={"NOTE ORDER","SPEED","OCTAVES","LENGTH"};
    for(unsigned i=0;i<4;i++){
        int x=9+113*(i%2),y=103+39*(i/2);
        if(prisma)soft_rect(x,y,109,35,PANEL_ROW);
        else cv_rect(x,y,109,35,PANEL_ROW);
        const char tag[]={'K',(char)('1'+i),0};
        panel_text(x+6,y+12,1,ink,ALIGN_LEFT,tag);
        panel_text(x+102,y+12,1,PANEL_OFF,ALIGN_RIGHT,meanings[i]);
        panel_text(x+54,y+30,2,C_WHITE,ALIGN_CENTER,values[i]);
    }
    if(learn_armed || perf_focus==PERF_MIDI){
        char cc[8];
        panel_uint(cc,learned_cc[learn_target]?learned_cc[learn_target]-1:0);
        panel_text(8,197,1,ink,ALIGN_LEFT,learn_armed?"MOVE A MIDI KNOB":"SEL: LEARN CC");
        panel_text(194,197,1,ink,ALIGN_RIGHT,learn_target<4?mix_label[learn_target]:fx_label[learn_target-4]);
        panel_text(232,197,1,C_WHITE,ALIGN_RIGHT,learned_cc[learn_target]?cc:"--");
        panel_text(120,211,1,PANEL_OFF,ALIGN_CENTER,"SELECT: TARGET    ENV: CLEAR");
    }else if(perf_focus==PERF_FILL || fill_active || fill_queued){
        panel_text(8,199,1,ink,ALIGN_LEFT,fill);
        if(fill_active || fill_queued)panel_fill_banner(232,199,ALIGN_RIGHT);
        else panel_text(232,199,1,C_WHITE,ALIGN_RIGHT,"REC: QUEUE");
        panel_text(120,212,1,PANEL_OFF,ALIGN_CENTER,"ALGORITHM: LENGTH");
    }else if(performance_status){
        panel_text(120,202,1,ink,ALIGN_CENTER,performance_status);
    }else if(chain_length || perf_focus==PERF_CHAIN){
        for(unsigned i=0;i<8;i++){
            const int x=9+i*28;
            const unsigned scene=scene_chain[i];
            cv_rect(x,184,25,13,i<chain_length?scene_ink[scene]:PANEL_ROW);
            if(i<chain_length){
                char tag[]={scene_names[scene][0],0};
                panel_text(x+12,193,1,C_BLACK,ALIGN_CENTER,tag);
                if(chain_run && i==chain_cursor)cv_rect(x,198,25,2,C_WHITE);
            }
        }
        panel_text(120,213,1,PANEL_OFF,ALIGN_CENTER,chain_run?"9 CLEAR   10 STOP":"1-4 ADD   9 CLEAR   10 RUN");
    }else{
        panel_text(120,201,1,PANEL_OFF,ALIGN_CENTER,arp_on?"RELEASE KEYS TO STOP":"WHITE KEYS PLAY SINGLE NOTES");
    }
    panel_text(120,232,1,ink,ALIGN_CENTER,"HOLD EDIT FOR SHORTCUTS");
}
#include "mdma_lab_lcd.c"
#include "mdma_help.c"

static void panel_render(void)
{
    static unsigned last_fill, last_bpm, last_master, last_transport;
    static uint32_t full_at;
    static bool initial_draw = true, last_saving;
    const bool show_help=edit_held && !edit_used && fm1_ms-edit_at>=500u &&
        !qa_save_pending && !(page==PAGE_SAVE && save_confirm) && !(page==PAGE_GLO && global_confirmation);
    if(show_help!=help_visible){help_visible=show_help;panel_dirty=true;}
    if(help_visible){
        if(panel_dirty){
            cv_begin(240,240,PANEL_BG);
            panel_help();
            for(unsigned row=0;row<240;row+=40)lcd_blit(0,row,240,40,cv_px+240u*row);
            panel_dirty=false;
        }
        return;
    }
    const unsigned fill = fill_active ? 2u : fill_queued ? 1u : 0u;
    const unsigned bpm = qa_source && qa_running ? qa_external_bpm : 0;
    const unsigned master = panel_master_level();
    const unsigned transport = qa_running;
    const unsigned interval=compact_fx?125u:audio_lite?80u:40u;
    const bool live_due = fm1_ms - panel_live_at >= interval;
    if(page==PAGE_LAB && fm1_ms-full_at>=(lab_tab==LAB_SCOPE?interval*2:500u) &&
       (lab_tab==LAB_SCOPE || lab_tab==LAB_SYSTEM))panel_dirty=true;
    if (panel_notice && !qa_save_pending && (int32_t)(fm1_ms - panel_notice_until) >= 0) {
        panel_notice = 0;
        if (page == PAGE_SAVE) panel_dirty = true;
    }
    static unsigned shown_scene,shown_cursor,shown_mutes;
    if(shown_mutes!=drum_mutes){
        shown_mutes=drum_mutes;
        if(page==PAGE_SEQ && !seq_layer)panel_dirty=true;
    }
    if(shown_scene!=live_scene || shown_cursor!=chain_cursor){
        shown_scene=live_scene;shown_cursor=chain_cursor;
        if(page==PAGE_HOME || page==PAGE_PERF)panel_dirty=true;
    }
    if(edit_until && (int32_t)(fm1_ms-edit_until)>=0){
        edit_until=0;if(page==PAGE_EDIT)panel_dirty=true;
    }
    if (fill != last_fill || bpm != last_bpm || transport != last_transport ||
        (page == PAGE_SAVE && qa_save_pending != last_saving))
        panel_dirty = true;
    if((page==PAGE_STAGE || (page==PAGE_MIX && mix_calibration)) &&
       groove_enabled && fm1_ms-full_at>=(audio_lite?250u:125u))panel_dirty=true;
    if(card_updates && !panel_dirty){
        for(unsigned i=0;i<4;i++)if(card_updates&(1u<<i)){
            cv_begin(54,26,PANEL_BG);
            panel_card(i,0,0);
            cv_blit(8+i*56,210);
        }
    }
    card_updates=0;
    const bool refresh_header = live_due && master != last_master;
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
    last_transport = transport;
    last_saving = qa_save_pending;
    panel_live_at = fm1_ms;
    if (!header_only) {
        for (unsigned layer = 0; layer < LAYER_COUNT; ++layer)
            visible_levels[layer] = panel_peak_width(layer);
        visible_playhead = panel_seq_playhead();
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
    case PAGE_PERF: panel_performance(); break;
    case PAGE_GLO: panel_global(); break;
    case PAGE_SAVE: panel_save(); break;
    case PAGE_SCL: panel_scl(); break;
    case PAGE_LAB: panel_lab(); break;
    }
    for (unsigned row = 0; row < rows; row += 40u)
        lcd_blit(0, row, 240, rows - row < 40u ? rows - row : 40u, cv_px + 240u * row);
}
