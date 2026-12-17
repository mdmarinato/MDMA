/* SPDX-License-Identifier: GPL-3.0-only */
/* Two complementary answer rhythms, short drum accents and the relative
 * brightness of the sustained bed. Bit zero is the first sixteenth. */
typedef struct {
    uint16_t bass,lead,accents;
    uint8_t colour,reply;
} Arrangement;
static const Arrangement arrangements[]={
    {0x4925,0x2449,0x0444, 96,4}, /* Buzios */
    {0x2949,0x4525,0x2290,112,2}, /* Rio */
    {0x4445,0x1515,0x4444,128,7}, /* Ibiza */
    {0x2925,0x5129,0x2244,104,4}, /* Ratanaba */
    {0x2145,0x1245,0x1010, 86,7}, /* Atlantis */
    {0x5291,0x2493,0x4284,122,3}, /* Babilonia */
    {0x4a53,0x2955,0x1442,146,4}, /* Pompeii */
    {0x2549,0x4545,0x2212,101,1}, /* Tartaria */
    {0x1145,0x2249,0x1104, 80,5}, /* Agartha */
    {0x5545,0x2a51,0x4442,152,7}, /* Zion */
    {0x492b,0x294b,0x2842,115,2}, /* Sodoma */
    {0x1919,0x5125,0x0818, 89,3}, /* Gomorra */
    {0x4929,0x4a45,0x1248,110,4}, /* Canudos */
    {0x1455,0x1551,0x4224,138,5}, /* Troia */
    {0x5351,0x5535,0x442a, 77,1}, /* Chornobil */
    {0x294b,0x2a93,0x2228,106,2}, /* Kosovo */
    {0x2149,0x2145,0x4044, 94,7}, /* Pangeia */
    {0x2915,0x4915,0x2442,143,5}, /* Leopoldina */
    {0x5245,0x5293,0x4482,131,4}  /* Sao Paulo */
};
_Static_assert(sizeof arrangements/sizeof *arrangements==FACTORY_COUNT+RECIPE_COUNT,"missing city arrangement");

static unsigned cycle_bars(unsigned mode)
{
    static const uint8_t bars[]={1,4,2,1,4,8,16};
    return bars[mode];
}

/* Keep the original motif on the first bar. Let the answer grow from
 * single notes to a counter-rhythm, then leave room for the turnaround. */
static unsigned arrangement_hits(unsigned bank,unsigned scene,unsigned bar,
                                 unsigned bars,unsigned motif,bool bass)
{
    const Arrangement *a=arrangements+bank;
    const unsigned answer=bass?a->bass:a->lead;
    unsigned hits=motif;
    if((bar&3u)==1)hits=answer;
    if((bar&3u)==2)hits=(motif&255u)|(answer&0xff00u);
    if((bar&3u)==3)hits=(answer&255u)|0x1100u;
    if(bar&4u)hits=(hits&0xff01u)|((hits&0x7eu)<<1);
    if(bar&8u)hits^=bass?0x0040u:0x0400u;
    if(!scene && (bar&3u)!=1)hits&=0x1155u;
    if(scene==2 && (bar&3u)!=1)hits=(hits&~0x0100u)|0x0080u;
    if(scene==3 && (bar&3u)!=1)hits|=0x2020u;
    if(bar+1==bars){
        static const uint16_t turn[]={0x1000,0x5000,0x9000,0xb000};
        hits=(hits&0x0fffu)|turn[scene];
    }
    return hits|1u;
}
