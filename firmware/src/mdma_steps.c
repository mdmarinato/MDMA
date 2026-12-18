/* Sparse per-step edits. Each non-neutral step occupies six bytes in the existing A/B sector. */
enum { SHAPE_CAP=16 };
typedef struct { uint16_t key; int8_t value[4]; } StepShape;
_Static_assert(sizeof(StepShape)==6,"unexpected step record size");
/* Session overflow is opt-in. The first 16 entries remain byte-compatible
 * with MGR6, including its sparse ordering and all eight cities. */
enum { LIVE_CAP=64 };
static StepShape step_shapes[LIVE_CAP];
static bool live_expand;
static unsigned edit_capacity(void){return live_expand?LIVE_CAP:SHAPE_CAP;}
static unsigned extra_steps(void)
{
    unsigned n=0;
    for(unsigned i=SHAPE_CAP;i<LIVE_CAP;++i)n+=step_shapes[i].key!=0;
    return n;
}
static void clear_live_steps(void)
{
    memset(step_shapes+SHAPE_CAP,0,(LIVE_CAP-SHAPE_CAP)*sizeof(StepShape));
}
static uint32_t edit_generation;
/* A stopped kit can borrow two bars without editing the player's layer
 * switches. The audio clock counts full bars, independent of LCD speed. */
enum { PREVIEW_WAIT=3 };
static struct {volatile bool ready,preview;volatile uint8_t bars;unsigned city,slot;uint16_t mask[6];} draft;
static bool preview_kit(void){return draft.preview && draft.ready && draft.bars;}
static unsigned step_key(unsigned city,unsigned slot,unsigned lane,unsigned step)
{
    return 1+(((city*32+slot)*6+lane)*16+step);
}
static int shape_index(unsigned key)
{
    for(unsigned i=0;i<edit_capacity();++i)if(step_shapes[i].key==key)return (int)i;
    return -1;
}
static bool shape_set(unsigned key,unsigned knob,int delta)
{
    int idx=shape_index(key);
    if(idx<0){idx=shape_index(0);if(idx<0)return false;}
    StepShape *p=step_shapes+idx;
    int v=p->value[knob]+delta;
    p->value[knob]=(int8_t)(v< -10?-10:v>10?10:v);
    p->key=(p->value[0]||p->value[1]||p->value[2]||p->value[3])?(uint16_t)key:0;
    return true;
}
enum { MELODY_GROUP=0x8000, STEP_AUTO=0, STEP_REST=-1, STEP_TIE=-2 };
static unsigned record_city(unsigned key){return ((key&0x7fffu)-1u)/3072u;}
static unsigned melody_key(unsigned city,unsigned layer,unsigned variation,unsigned step)
{
    return MELODY_GROUP|(1u+city*3072u+(layer==3?32u:layer==2?64u:layer==5?96u:0u)+variation*4u+step/4u);
}
static int melody_value(unsigned city,unsigned layer,unsigned variation,unsigned step)
{
    int idx=shape_index(melody_key(city,layer,variation,step));
    return idx<0?STEP_AUTO:step_shapes[idx].value[step&3u];
}
static bool melody_write(unsigned city,unsigned layer,unsigned variation,unsigned step,int value)
{
    unsigned key=melody_key(city,layer,variation,step);
    int idx=shape_index(key);
    if(idx<0 && !value)return true;
    if(idx<0)idx=shape_index(0);
    if(idx<0)return false;
    StepShape *group=&step_shapes[idx];
    group->value[step&3u]=(int8_t)value;
    group->key=group->value[0]||group->value[1]||group->value[2]||group->value[3]?key:0;
    return true;
}
static bool draft_matches(unsigned city,unsigned slot){return draft.ready && draft.city==city && draft.slot==slot;}
static uint16_t live_mask(unsigned city,unsigned lane,unsigned slot){
    if(draft.preview && draft_matches(city,slot))return draft.mask[lane];
    return drum_edit_mask(city,lane,slot);
}

/* The high half of each city's key range holds grouped notes, lane rules
 * shared by the four scenes, then one drum bus lock per scene and step. */
enum { RULE_BASE=128, LOCK_BASE=896, EDIT_END=1408 };
static unsigned rule_key(unsigned city,unsigned slot,unsigned lane,unsigned step)
{
    return MELODY_GROUP|(1+city*3072+RULE_BASE+((slot/4)*6+lane)*16+step);
}
static unsigned lock_key(unsigned city,unsigned slot,unsigned step)
{
    return MELODY_GROUP|(1+city*3072+LOCK_BASE+slot*16+step);
}
static bool rule_edit(unsigned key,unsigned knob,int delta)
{
    static const int low[]={-100,0,0,-10},high[]={0,3,3,10};
    int idx=shape_index(key);
    if(idx<0)idx=shape_index(0);
    if(idx<0)return false;
    StepShape *p=&step_shapes[idx];
    int v=p->value[knob]+delta;
    p->value[knob]=v<low[knob]?low[knob]:v>high[knob]?high[knob]:v;
    p->key=(p->value[0]||p->value[1]||p->value[2]||p->value[3])?key:0;
    return true;
}
static void step_locks(unsigned city,unsigned slot,unsigned step)
{
    int idx=shape_index(lock_key(city,slot,step));
    for(unsigned k=0;k<4;k++)drum_lock[k]=idx<0?0:step_shapes[idx].value[k];
}
