/* The panel and MIDI poll on the main thread. Voices consume events in the audio interrupt. */
typedef struct {uint8_t layer,key,velocity;uint32_t inc;} KeyHit;
static volatile KeyHit key_hits[32];
static volatile unsigned key_in,key_out;
static volatile uint32_t key_gate[6];
static volatile unsigned key_pending;
static struct {unsigned id,layer,inc;} key_stack[64];
static unsigned key_used;
static void key_release(unsigned id)
{
    for(unsigned i=0;i<key_used;++i){
        if(key_stack[i].id!=id)continue;
        const unsigned layer=key_stack[i].layer;
        for(unsigned j=i+1;j<key_used;++j)key_stack[j-1]=key_stack[j];
        --key_used;
        unsigned pitch=0;
        for(unsigned j=key_used;j>0;--j)if(key_stack[j-1].layer==layer){pitch=key_stack[j-1].inc;break;}
        key_gate[layer]=pitch;
        return;
    }
}
/* MIDI source and channel IDs occupy at most six bits above the note. */
enum { MIDI_KEY_BASE = 1u << 15 };
static unsigned midi_key_id(unsigned channel_id,unsigned note)
{
    return MIDI_KEY_BASE+(channel_id<<8)+note;
}

static void key_release_midi_channels(unsigned channel_id,unsigned count)
{
    const unsigned first=midi_key_id(channel_id,0);
    const unsigned span=(count-1u)*256u+128u;
    unsigned used=0,changed=0;
    for(unsigned i=0;i<key_used;i++){
        if(key_stack[i].id-first<span)changed|=1u<<key_stack[i].layer;
        else key_stack[used++]=key_stack[i];
    }
    key_used=used;
    if(!changed)return;
    uint32_t remaining[6]={0};
    for(unsigned i=0;i<used;i++)remaining[key_stack[i].layer]=key_stack[i].inc;
    for(unsigned layer=0;layer<6;layer++)
        if(changed&(1u<<layer))key_gate[layer]=remaining[layer];
}
static void key_release_midi_channel(unsigned channel_id)
{
    key_release_midi_channels(channel_id,1);
}
static void key_press_velocity(unsigned id,unsigned layer,unsigned key,unsigned inc,unsigned velocity)
{
    if(layer==0 || layer==2 || layer==5){
        unsigned next=(key_in+1)&31;
        if(next==key_out)return;
        key_hits[key_in]=(KeyHit){layer,key,velocity,inc};
        key_in=next;
    }else{
        key_release(id);
        if(key_used==64)key_release(key_stack[0].id);
        key_stack[key_used].id=id;key_stack[key_used].layer=layer;key_stack[key_used++].inc=inc;
        mod_trigger(layer,velocity);
        key_gate[layer]=inc;
    }
    key_pending=1;
}
static void key_press(unsigned id,unsigned layer,unsigned key,unsigned inc)
{
    key_press_velocity(id,layer,key,inc,100);
}
static void keys_audio(void)
{
    while(key_out!=key_in){
        const KeyHit hit=key_hits[key_out];key_out=(key_out+1)&31;
        const unsigned bank=city_pattern_bank(layer_origin[active_city][hit.layer]);
        if(hit.layer==0){
            drum_hit(hit.key%6,hit.key,0,1000);
        }else if(hit.layer==2)hit_start(false,hit.inc,14112,1000,64,bank);
        else hit_start(true,voice_scale(hit.inc,23831),8820,650,64,bank);
        mod_velocity[hit.layer]=hit.velocity;
    }
    manual_amb_inc=key_gate[4]/2;
    manual_bass_inc=key_gate[1]/2;
    if(key_gate[3])lead_hand_pitch=key_gate[3];
    key_pending=0;
}
