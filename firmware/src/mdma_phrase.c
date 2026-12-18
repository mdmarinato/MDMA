/* SPDX-License-Identifier: GPL-3.0-only */
/* Each city owns a rhythm (low bit first) and a six-note motif in scale
 * degrees. Index by sound origin, never by a movable save slot. */
typedef struct {uint16_t hits;uint8_t notes[6];} Phrase;
static const Phrase phrases[]={
    {0x2549,{0,2,4,7,5,4}}, /* Buzios */
    {0x4925,{2,4,5,4,2,0}}, /* Rio */
    {0x1555,{4,7,4,5,4,2}}, /* Ibiza */
    {0x2529,{0,4,2,7,5,4}}, /* Ratanaba */
    {0x1145,{7,5,4,2,4,1}}, /* Atlantis */
    {0x5291,{0,3,2,4,6,5}}, /* Babilonia */
    {0x2953,{4,4,7,6,4,2}}, /* Pompeii */
    {0x4549,{0,1,4,5,7,5}}, /* Tartaria */
    {0x1225,{2,0,4,7,4,2}}, /* Agartha */
    {0x2a55,{0,4,7,4,9,7}}, /* Zion */
    {0x494b,{5,4,2,1,0,2}}, /* Sodoma */
    {0x5119,{0,0,3,4,2,1}}, /* Gomorra */
    {0x4a49,{4,2,0,2,4,7}}, /* Canudos */
    {0x1451,{0,4,5,7,9,7}}, /* Troia */
    {0x5535,{0,1,0,4,3,1}}, /* Chornobil */
    {0x2a93,{2,5,4,2,4,0}}, /* Kosovo */
    {0x2145,{7,4,2,0,2,4}}, /* Pangeia */
    {0x2915,{0,2,5,4,7,9}}, /* Leopoldina */
    {0x524b,{4,2,4,7,5,2}}  /* Sao Paulo */
};
_Static_assert(sizeof phrases/sizeof *phrases==FACTORY_COUNT+RECIPE_COUNT,"missing phrase");

typedef struct {int note,reply; unsigned velocity;} PhraseStep;
static PhraseStep phrase_step(unsigned bank,unsigned scene,unsigned variation,
                              unsigned position,unsigned tuning,unsigned mode)
{
    const Phrase *p=&phrases[bank];
    const unsigned bars=cycle_bars(mode), bar=(position>>4)&(bars-1u);
    const unsigned step=position&15u,bit=1u<<step;
    unsigned hits=p->hits;
    if(mode>=4)hits=arrangement_hits(bank,scene,bar,bars,hits,false);
    else{
        /* Thin the intro, add an anticipation in tension and a pickup at peak. */
        if(!scene)hits&=0x555du;
        if(scene==2)hits|=0x0080u;
        if(scene==3)hits|=0x8020u;
        if(bar==1)hits=(hits&255u)|((hits&0x7f00u)<<1);
        if(bar==2)hits^=0x0040u;
        if(bar==3)hits=(hits&0xffu)|0x1200u;
    }
    /* Density thins the score without drawing from any voice RNG. Keep the
     * downbeat and final resolution even at a one percent setting. */
    const unsigned density=studio[PHRASE_DENSITY];
    if(density && density<100){
        for(unsigned i=1;i<16;i++)if((hits&(1u<<i)) && !((bar&3u)==3 && i==12)){
            const unsigned seed=bank*512+variation*64+bar*16+i;
            if((pattern_hash(seed)>>16)*100u >= density*65536u)hits&=~(1u<<i);
        }
    }
    PhraseStep result={STEP_REST,0,100};
    if(hits&bit){
        unsigned index=variation%6u;
        for(unsigned mask=hits&(bit-1);mask;mask&=mask-1)++index;
        unsigned degree=p->notes[index%6u];
        if((bar&3u)==1)degree=p->notes[5u-index%6u];
        if((bar&3u)==2 && step>=8)degree+=2;
        if((bar&3u)==3 && step>=8)degree=step==12?0:4;
        if(mode>=4 && bar>=4 && step && step<12)degree=(degree+arrangements[bank].reply)%10u;
        result.note=24+lead_scale_degree(degree,tuning);
        unsigned weak=(step&3u)?(step&1u)?46:29:step?14:0;
        result.velocity-=weak*studio[PHRASE_ACCENT]/127u;
    }else if((hits&(bit>>1)) && !(step&2u)){
        result.note=STEP_TIE;
    }else if((step==6 || step==14) && studio[PLUCK_REPLY]){
        unsigned degree=mode>=4?arrangements[bank].reply+(bar&1u?2u:0u):bar==3 && step==14?7:p->notes[(variation+(step>>3)+bar)%6]+2;
        result.reply=24+lead_scale_degree(degree,tuning);
    }
    return result;
}
