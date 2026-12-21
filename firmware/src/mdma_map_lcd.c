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

typedef struct {uint32_t mix,fx;int x,y;bool on;} MapStrip;

static MapStrip map_strip(unsigned layer,unsigned order)
{
    unsigned horizontal=map_axis(XY_X),vertical=map_axis(XY_Y);
    const bool moving=!map_static && stage_enabled && groove_enabled;
    MapStrip state;
    if(layer<LAYER_COUNT){
        state.mix=moving?stage_mix[layer]:pack_controls(panel_mix[active_city][layer]);
        state.fx=moving?stage_fx[layer]:pack_controls(panel_fx[active_city][layer]);
        state.on=(qa_ready_mask & listen_mask & (1u<<layer))!=0;
    }else{
        const unsigned post=layer-LAYER_COUNT;
        state.mix=pack_controls(post_controls[post].mix);
        const uint32_t recorded=scene_effects(layer);
        state.fx=recorded?recorded&0x7f7f7f7fu:pack_controls(post_controls[post].fx);
        state.on=(state.mix&127) && (post==POST_SAMPLE?
            creative_playing(creative_state()):vocal_list_active());
    }
    int neutral=30+36*(int)order;
    if(layer>=LAYER_COUNT)neutral=layer==LAYER_COUNT+POST_SAMPLE?188:55;
    const int offset=axis_value(horizontal,state.mix,state.fx)-64;
    state.x=neutral+offset*(offset<0?neutral-18:222-neutral)/64;
    state.y=130-(axis_value(vertical,state.mix,state.fx)-64)*120/127;
    return state;
}

#if defined(MDMA_TARGET) || defined(MDMA_ACCESS_TEST)
static void map_record_state(uint8_t *v)
{
    unsigned bpm=qa_source && qa_running?qa_external_bpm:groove_edits[active_city].bpm;
    if(bpm>240)bpm=240;
    const bool moving=!map_static && stage_enabled && groove_enabled;
    unsigned enabled=0,present=0;
    v[0]=active_city;v[1]=playing_city;v[2]=live_scene;
    v[3]=bpm&127u;v[4]=bpm>>7;
    v[5]=(panel_running()?1u:0u)|(moving?2u:0u)|(map_static?4u:0u);
    v[10]=map_axis(XY_X);v[11]=map_axis(XY_Y);
    const unsigned count=(LAYER_COUNT+1u+!!creative_ready());
    for(unsigned i=0;i<count;i++){
        unsigned layer=list_layer(i);
        present|=1u<<layer;
        MapStrip state=map_strip(layer,i);
        if(state.on)enabled|=1u<<layer;
        uint8_t *row=v+12+10*layer;
        row[0]=(state.mix>>8)&127u;row[1]=(state.mix>>16)&127u;
        for(unsigned k=0;k<4;k++)row[2+k]=(state.fx>>(k*8))&127u;
        row[6]=state.mix&127u;row[7]=(state.mix>>24)&127u;
        row[8]=state.x/2;row[9]=state.y/2;
    }
    v[6]=enabled&127u;v[7]=enabled>>7;
    v[8]=present&127u;v[9]=present>>7;
}
#endif

static void panel_stage(void)
{
    if(motion_menu){panel_motion();return;}
    const unsigned horizontal=map_axis(XY_X),vertical=map_axis(XY_Y),count=LIST_COUNT;
    MapStrip state[LAYER_COUNT+POST_COUNT];
    PanelRect boxes[LAYER_COUNT+POST_COUNT+2] = {{9,57,55,14},{175,190,56,14}};
    unsigned boxes_used = 2, focus=0;
    for(unsigned i=0;i<count;i++){
        const unsigned layer=list_layer(i);
        state[layer]=map_strip(layer,i);
        if(list_selected(layer))focus=i;
    }
    shown_sample=creative_state();shown_sample_waiting=creative_bar_waiting();shown_sample_ready=creative_ready();shown_vocal=vocal_list_active();
    panel_header("MAP",display_palette->accent);
    panel_play_context(map_static?"STATIC VIEW":"LIVE VIEW");
    cv_rect(5, 55, 230, 151, PANEL_ROW);
    cv_line(6, 130, 233, 130, PANEL_DIM);
    cv_line(120, 56, 120, 204, PANEL_DIM);
    panel_text(10,67,1,PANEL_OFF,ALIGN_LEFT,"Y");
    panel_text(22,67,1,C_WHITE,ALIGN_LEFT,axis_names[vertical]);
    panel_text(178,201,1,PANEL_OFF,ALIGN_LEFT,"X");
    panel_text(230,201,1,C_WHITE,ALIGN_RIGHT,axis_names[horizontal]);
    for (unsigned i = 0; i < count; ++i) {
        const unsigned layer=list_layer((focus+i+1)%count);
        const bool selected=list_selected(layer);
        const uint16_t tone=list_ink(layer);
        const int radius=selected?7:5;
        const int fill=state[layer].on?2*radius*(int)(state[layer].mix&127u)/127:0;
        panel_circle(state[layer].x,state[layer].y,radius,state[layer].on?tone:PANEL_OFF,tone,fill);
        if(selected)panel_circle(state[layer].x,state[layer].y,11,tone,PANEL_BG,0);
    }
    for (unsigned i = 0; i < count; ++i) {
        const unsigned layer=list_layer((focus+count-i)%count);
        const int x=state[layer].x,y=state[layer].y;
        const char *name=layer<LAYER_COUNT?layer_label[layer]:layer==LAYER_COUNT+POST_SAMPLE?"SAMPLE":"VOCAL";
        static const int8_t offsets[][2] = {{11,-7},{-37,-7},{11,7},{-37,7},{11,-21},{-37,-21},{-13,-31},{-13,23}};
        PanelRect best={0};
        const int width=8+6*panel_text_length(name);
        int best_score=100000;
        const unsigned nearby=sizeof offsets/sizeof offsets[0];
        for(unsigned candidate=0;candidate<nearby+32;++candidate){
            PanelRect r={0,0,width,13};
            if(candidate<nearby){
                int left=x+offsets[candidate][0],top=y+offsets[candidate][1];
                if(offsets[candidate][0]==-37)left+=26-width;
                r.x=left<11?11:left>229-width?229-width:left;
                r.y=top<56?56:top>192?192:top;
            }else{
                if(candidate==nearby && best.width)break;
                const unsigned slot=candidate-nearby;
                r.x=35+56*(slot%4)-width/2;
                r.y=58+19*(slot/4);
            }
            unsigned box=0;
            while(box<boxes_used && !panel_overlap(r,boxes[box]))++box;
            if(box<boxes_used)continue;
            int score=0;
            for(unsigned j=0;j<count;++j){
                const MapStrip p=state[list_layer(j)];
                score+=panel_overlap(r,(PanelRect){p.x-6,p.y-6,13,13});
            }
            if(candidate>=nearby){
                const int dx=r.x+width/2-x,dy=r.y+6-y;
                score=2*score+(dx<0?-dx:dx)+(dy<0?-dy:dy);
            }
            if(score<best_score){best_score=score;best=r;}
            if(!score)break;
        }
        if(!best.width)continue;
        boxes[boxes_used++]=best;
        cv_rect(best.x,best.y,best.width,best.height,PANEL_BG);
        const bool selected=list_selected(layer);
        const uint16_t tone=list_ink(layer);
        if(selected)panel_box(best.x,best.y,best.width,best.height,tone);
        panel_text(best.x+4,best.y+10,1,selected?tone:C_WHITE,ALIGN_LEFT,name);
    }
    panel_cards();
}
