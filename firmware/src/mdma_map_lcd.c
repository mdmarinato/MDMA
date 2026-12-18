/* SPDX-License-Identifier: GPL-3.0-only */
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

static const uint8_t motion_control[]={XY_X,XY_Y,XY_PATH,XY_SPEED,XY_SIZE,XY_SEND};
static const char *const path_names[]={"ORIGINAL","CIRCLE","ELLIPSE","PENDULUM","SMOOTH RANDOM","LISSAJOUS"};
static const char *const axis_names[]={"PAN","FILTER","REVERB","DELAY"};

static unsigned map_axis(unsigned param)
{
    unsigned axis=studio[XY_PATH]?studio[param]:0;
    return param==XY_Y && axis<2?1-axis:axis;
}

static const char *motion_value(unsigned param,char *number)
{
    if(param==XY_PATH)return path_names[studio[param]];
    if(param==XY_X || param==XY_Y){
        unsigned axis=studio[param];
        return axis_names[param==XY_Y && axis<2?1-axis:axis];
    }
    if(param==XY_SIZE && !studio[param])return "DEFAULT 48";
    panel_uint(number,studio[param]+(param==XY_SPEED));
    return number;
}

static void panel_motion(void)
{
    static const char *const controls[]={"SELECT","ALGORITHM","KNOB 1","KNOB 2","KNOB 3","KNOB 4"};
    static const char *const names[]={"X","Y","PATH","CYCLES","SIZE","REVERB"};
    const uint16_t ink=display_palette->accent;
    panel_header("MOTION",ink);
    for(unsigned i=0;i<6;i++){
        char digits[12];
        int y=43+26*i;
        cv_rect(8,y,224,23,PANEL_ROW);
        panel_text(13,y+15,1,ink,ALIGN_LEFT,controls[i]);
        panel_text(81,y+15,1,PANEL_OFF,ALIGN_LEFT,names[i]);
        panel_text(226,y+15,1,C_WHITE,ALIGN_RIGHT,motion_value(motion_control[i],digits));
    }
    panel_text(120,214,1,ink,ALIGN_CENTER,studio[XY_PATH]?"CYCLES PER EIGHT BEATS":"TURN KNOB 1 TO USE CUSTOM SETTINGS");
    panel_text(120,232,1,PANEL_OFF,ALIGN_CENTER,project_mode?"RELEASE RECORD TO RETURN":"TEMPORARY UNTIL SAVED AS A PROJECT");
}

static int axis_value(unsigned axis,uint32_t mix,uint32_t fx)
{
    return (axis<2?mix>>(8+axis*8):fx>>((axis-2)*8))&127;
}

static void panel_stage(void)
{
    if(motion_menu){panel_motion();return;}
    const unsigned horizontal=map_axis(XY_X),vertical=map_axis(XY_Y);
    int x[LAYER_COUNT], y[LAYER_COUNT];
    PanelRect boxes[8] = {{9,57,55,14},{175,190,56,14}};
    unsigned boxes_used = 2;
    panel_header("MAP",display_palette->accent);
    const unsigned path=studio[XY_PATH];
    panel_play_context(map_static?"STATIC":path==4?"RANDOM":path_names[path]);
    cv_rect(5, 55, 230, 151, PANEL_ROW);
    cv_line(6, 130, 233, 130, PANEL_DIM);
    cv_line(120, 56, 120, 204, PANEL_DIM);
    panel_text(10,67,1,PANEL_OFF,ALIGN_LEFT,"Y");
    panel_text(22,67,1,C_WHITE,ALIGN_LEFT,axis_names[vertical]);
    panel_text(178,201,1,PANEL_OFF,ALIGN_LEFT,"X");
    panel_text(230,201,1,C_WHITE,ALIGN_RIGHT,axis_names[horizontal]);
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = layer_order[i];
        const uint8_t *mix = panel_mix[active_city][layer];
        const bool moving=!map_static && stage_enabled && groove_enabled;
        const uint32_t live=moving?stage_mix[layer]:pack_controls(mix);
        const uint32_t fx=moving?stage_fx[layer]:pack_controls(panel_fx[active_city][layer]);
        const int offset=axis_value(horizontal,live,fx)-64, neutral=30+36*(int)i;
        x[layer]=neutral+offset*(offset<0?neutral-18:222-neutral)/64;
        y[layer]=130-(axis_value(vertical,live,fx)-64)*120/127;
    }
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = (selected_layer + i + 1) % LAYER_COUNT;
        const bool selected = layer == selected_layer, on = qa_ready_mask & listen_mask & (1u << layer);
        const int radius = selected ? 7 : 5;
        const int fill = on ? 2 * radius * panel_mix[active_city][layer][MIX_VOL] / 127 : 0;
        panel_circle(x[layer], y[layer], radius, on ? layer_ink[layer] : PANEL_OFF, layer_ink[layer], fill);
        if (selected) panel_circle(x[layer], y[layer], 11, layer_ink[layer], PANEL_BG, 0);
    }
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = (selected_layer + LAYER_COUNT - i) % LAYER_COUNT;
        static const int8_t offsets[][2] = {{11,-7},{-37,-7},{11,7},{-37,7},{11,-21},{-37,-21},{-13,-31},{-13,23}};
        PanelRect best = {0};
        const int width=8+6*panel_text_length(layer_label[layer]);
        int best_score = 100000;
        const unsigned nearby=sizeof offsets / sizeof offsets[0];
        for (unsigned candidate = 0; candidate < nearby+24; ++candidate) {
            PanelRect r = {0,0,width,13};
            if(candidate<nearby){
                int left = x[layer] + offsets[candidate][0], top = y[layer] + offsets[candidate][1];
                if(offsets[candidate][0]==-37)left+=26-width;
                r.x=left < 11 ? 11 : left > 229-width ? 229-width : left;
                r.y=top < 56 ? 56 : top > 192 ? 192 : top;
            }else{
                /* Equal FX values can stack all six dots. Only search this
                 * grid when every nearby label would hide another. Each of
                 * the five previous labels can cover at most four slots. */
                if(candidate==nearby && best.width)break;
                const unsigned slot=candidate-nearby;
                r.x=35+56*(slot%4)-width/2;
                r.y=74+20*(slot/4);
            }
            unsigned box=0;
            while(box<boxes_used && !panel_overlap(r,boxes[box]))++box;
            if(box<boxes_used)continue;
            int score = 0;
            for (unsigned j = 0; j < LAYER_COUNT; ++j)
                score += panel_overlap(r, (PanelRect){x[j]-6,y[j]-6,13,13});
            if(candidate>=nearby){
                const int dx=r.x+width/2-x[layer],dy=r.y+6-y[layer];
                score=2*score+(dx<0?-dx:dx)+(dy<0?-dy:dy);
            }
            if (score < best_score) { best_score = score; best = r; }
            if(!score)break;
        }
        boxes[boxes_used++] = best;
        cv_rect(best.x, best.y, best.width, best.height, PANEL_BG);
        const bool selected = layer == selected_layer;
        if (selected) panel_box(best.x, best.y, best.width, best.height, layer_ink[layer]);
        panel_text(best.x + 4, best.y + 10, 1, selected ? layer_ink[layer] : C_WHITE, ALIGN_LEFT, layer_label[layer]);
    }
    panel_cards();
}
