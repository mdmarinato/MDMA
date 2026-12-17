/* SPDX-License-Identifier: GPL-3.0-only */
/* A root, fifth or pickup can land between the straight kick and snare.
 * Bits run from step 1 at the LSB. Ties occupy only gaps after an attack. */
typedef struct {uint16_t hits,ties;uint8_t degrees[4];} BassLine;
static const BassLine bass_lines[]={
    {0x4949,0x2222,{0,4,0,2}}, /* Buzios */
    {0x2525,0x4242,{0,2,4,5}}, /* Rio */
    {0x4445,0x8888,{0,0,7,4}}, /* Ibiza */
    {0x2929,0x4252,{0,4,2,4}}, /* Ratanaba */
    {0x1149,0x2222,{0,0,5,4}}, /* Atlantis */
    {0x2493,0x4824,{0,2,3,4}}, /* Babilonia */
    {0x4a55,0x8488,{0,7,0,4}}, /* Pompeii */
    {0x2545,0x4282,{0,1,4,1}}, /* Tartaria */
    {0x1249,0x2412,{0,4,5,2}}, /* Agartha */
    {0x5555,0x8080,{0,7,4,7}}, /* Zion */
    {0x4925,0x8242,{0,5,4,2}}, /* Sodoma */
    {0x1929,0x2252,{0,0,3,1}}, /* Gomorra */
    {0x4929,0x8252,{0,2,0,5}}, /* Canudos */
    {0x1451,0x28a2,{0,4,7,5}}, /* Troia */
    {0x5355,0x8482,{0,1,0,3}}, /* Chornobil */
    {0x294b,0x4214,{0,2,4,0}}, /* Kosovo */
    {0x2149,0x4222,{0,5,2,4}}, /* Pangeia */
    {0x2915,0x422a,{0,4,2,7}}, /* Leopoldina */
    {0x52a5,0xa442,{0,7,2,4}}  /* Sao Paulo */
};
_Static_assert(sizeof bass_lines/sizeof *bass_lines==FACTORY_COUNT+RECIPE_COUNT,"missing bass line");

static int bass_phrase(unsigned bank,unsigned scene,unsigned variation,unsigned pos,
                       unsigned tuning,unsigned mode,unsigned *velocity)
{
    const BassLine *p=&bass_lines[bank];
    unsigned bars=cycle_bars(mode), bar=(pos>>4)&(bars-1u);
    unsigned step=pos&15u,bit=1u<<step,hits=p->hits;
    if(mode>=4)hits=arrangement_hits(bank,scene,bar,bars,hits,true);
    else{
        if(bar==1)hits=(hits&255u)|((hits&0x7f00u)<<1);
        if(bar==2)hits^=0x0040u;
        if(bar==3)hits=(hits&255u)|0x1500u;
        /* Leave the first figure recognizable. Shape the answer by scene. */
        if(!scene)hits&=bar?0x1115u:0x555du;
        if(scene==2)hits|=0x0080u;
        if(scene==3)hits|=0x8020u;
    }
    if(!(hits&bit)){
        if(((hits<<1)&bit) && ((p->ties&bit) || ((bar&3u)==3 && step==13)))return STEP_TIE;
        return STEP_REST;
    }
    unsigned index=variation;
    for(unsigned mask=hits&(bit-1);mask;mask&=mask-1)++index;
    unsigned degree=step?p->degrees[(index+bar)&3u]:0;
    if((variation&4u) && (step&3u)==2)degree=7-degree;
    if((bar&3u)==3 && step>=8)degree=step==12?0:4;
    *velocity=step==0?112:!(step&3u)?102:(step&1u)?76:89;
    return (int)lead_scale_degree(degree,tuning)+12;
}

/* Use a short envelope on each new attack. Portamento joins sounding
 * neighbours only. A rest must never scoop up from a previous pitch. */
static void bass_strike(unsigned note,unsigned velocity,unsigned period,unsigned decay,unsigned env)
{
    unsigned inc=groove_inc(note-24);
    unsigned glide=acid.held && acid.gain?studio[BASS_GLIDE]*period/160u:0;
    unsigned top=210+env*velocity/92;
    acid.held=false;
    acid_note(inc,210,top>2200?2200:top,decay,420,true,glide,265,
              velocity*51200u,0,velocity);
    acid.held=true;
    acid.release=155;
}
