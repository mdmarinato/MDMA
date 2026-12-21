/* SPDX-License-Identifier: GPL-3.0-only */
/* Post inserts for the two session sources. They stay on opposite sides
 * of USB capture, so neither can send into the other's delay line. */
enum { POST_SAMPLE, POST_VOCAL, POST_COUNT };
typedef struct { uint8_t mix[4],fx[4],eq[4]; } PostControls;
#define POST_DEFAULTS {{127,64,64,64},{0,0,0,0},{9,9,9,9}}
static PostControls post_controls[POST_COUNT]={POST_DEFAULTS,POST_DEFAULTS};
static volatile unsigned post_peak[POST_COUNT],post_generation;
typedef struct {
    MixFilter filter;
    EqWeights eq;
    uint32_t mix,fx,serial;
    unsigned tick,di,ai,bi,tail;
    int8_t live_offset[4];
    int32_t sum[2],last[2],target[2],room,echo,feed;
    int16_t delay[512],a[137],b[101];
} PostState;
static PostState post_state[POST_COUNT];

static void post_reset(unsigned id)
{
    PostState *p=&post_state[id];
    memset(p,0,sizeof *p);
    p->serial=post_generation;
    memset(&layer_effects[LAYER_COUNT+id],0,sizeof layer_effects[0]);
    memset(eq_state[LAYER_COUNT+id],0,sizeof eq_state[0]);
    post_peak[id]=0;
}

/* One control latch per block. The neutral path preserves every sample. */
static int post_begin(unsigned id)
{
    PostState *p=&post_state[id];
    if(p->serial!=post_generation)post_reset(id);
    const PostControls *v=&post_controls[id];
    unsigned scene=scene_effects(LAYER_COUNT+id);
    uint32_t target[]={pack_controls(v->mix),scene?scene&0x7f7f7f7fu:pack_controls(v->fx)};
    /* Apply the temporary master gesture after scene FX without writing
     * to either source. Match the synth layers' short block-rate slew. */
    if(gesture_active || p->live_offset[0] || p->live_offset[1] ||
       p->live_offset[2] || p->live_offset[3]){
        for(unsigned k=0;k<4;k++){
            int want=gesture_active?live_gesture[k]/2:0;
            int delta=want-p->live_offset[k];
            p->live_offset[k]+=delta>8?8:delta< -8?-8:delta;
        }
        strip_add(target,MIX_FLT,p->live_offset[0]);
        strip_add(target,4+FX_DLY,p->live_offset[1]);
        strip_add(target,4+FX_REV,p->live_offset[2]);
        strip_add(target,4+FX_SAT,p->live_offset[3]);
    }
    uint32_t mix=target[0],fx=target[1],eq=pack_controls(v->eq);
    /* Returning to dry must not keep the low-rate insert clock running
     * indefinitely on a continuous input. */
    if(p->tail && !fx && eq==0x09090909u && ((mix>>16)&127)==64)post_reset(id);
    p->mix=mix;
    p->fx=fx;
    p->eq=eq==0x09090909u?(EqWeights){0}:eq_weights(eq);
    post_peak[id]=post_peak[id]*15u/16;
    return p->fx || p->eq.direct || p->mix!=0x4040407fu || panel_meter_active || p->tail;
}

/* A short feedback delay and two mutually diffused room taps. The delay
 * runs at 5512.5 Hz. Inputs are averaged before each rate change. */
static void post_space(PostState *p,int x)
{
    int a=p->a[p->ai],b=p->b[p->bi];
    int room=(x*(int)(p->fx&127))>>7;
    p->a[p->ai]=qa_clip16(room+((a+b)*3>>3));
    p->b[p->bi]=qa_clip16(room+((b-a)*3>>3));
    p->room=(a+b)>>2;
    if(++p->ai==137)p->ai=0;
    if(++p->bi==101)p->bi=0;
    int feed=(x*(int)((p->fx>>8)&127))>>7;
    if(p->tick&4u)p->feed=feed;
    else{
        p->echo=p->delay[p->di];
        p->delay[p->di]=qa_clip16((p->feed+feed+p->echo)>>1);
        p->di=(p->di+1)&511;
    }
}

static void post_frame(unsigned id,int *left,int *right)
{
    PostState *p=&post_state[id];
    unsigned layer=LAYER_COUNT+id,pan=p->mix>>8&127,vol=p->mix&127;
    int v[2]={*left,*right};
    if(p->eq.direct || p->fx || ((p->mix>>16)&127)!=64 || p->tail){
        p->sum[0]+=v[0];p->sum[1]+=v[1];
        if(!(++p->tick&3u)){
            for(unsigned c=0;c<2;c++){
                int x=p->sum[c]/4;
                p->sum[c]=0;
                if(p->eq.direct)x=layer_eq(layer,c,x,&p->eq);
                v[c]=qa_clip16(qa_filter(x,(p->mix>>16)&127,p->mix>>24,&p->filter,c));
            }
            qa_effects(&layer_effects[layer],p->fx,&v[0],&v[1]);
            post_space(p,(v[0]+v[1])/2);
            for(unsigned c=0;c<2;c++){
                p->last[c]=p->target[c];
                p->target[c]=qa_clip16(v[c]+p->room+p->echo/2);
            }
        }
        for(unsigned c=0;c<2;c++)v[c]=p->last[c]+(p->target[c]-p->last[c])*(int)(p->tick&3u)/4;
        if(*left || *right)p->tail=(p->fx&65535)?44100:128;
        else if(p->tail)--p->tail;
    }
    if(pan>64)v[0]=v[0]*(127-(int)pan)/63;
    if(pan<64)v[1]=v[1]*(int)pan/64;
    *left=vol==127?v[0]:v[0]*(int)vol/127;
    *right=vol==127?v[1]:v[1]*(int)vol/127;
    if(panel_meter_active){
        unsigned l=*left<0?-*left:*left,r=*right<0?-*right:*right;
        if(l>post_peak[id])post_peak[id]=l;
        if(r>post_peak[id])post_peak[id]=r;
    }
}

#if defined(MDMA_TARGET) && MDMA_NETWORK
int mdma_clip_post_begin(int playing)
{
    static int was_playing;
    if(!playing && was_playing)post_reset(POST_SAMPLE);
    was_playing=playing;
    return playing && post_begin(POST_SAMPLE);
}
void mdma_clip_post_frame(int *l,int *r){post_frame(POST_SAMPLE,l,r);}
#endif
