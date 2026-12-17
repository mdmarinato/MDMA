/* SPDX-License-Identifier: GPL-3.0-only */
/* MGR7 is a compressed MGR6 image plus additional sparse edits and
 * project-wide controls. Only the foreground service uses these buffers. */
enum {
    PROJECT_MAGIC=0x3752474d,
    P_ROUTES=SHAPE_START+LIVE_CAP*6, P_ENV=P_ROUTES+24*4,
    P_CENTS=P_ENV+6*6, P_MUTES=P_CENTS+12, P_STUDIO=P_MUTES+4,
    P_PHRASE=P_STUDIO+PHRASE_MODE, PHRASE_MAGIC=0x31524850, /* PHR1 */
    P_BASS=P_STUDIO+BASS_CYCLE, BASS_MAGIC=0x32524850, /* PHR2 */
    ARRANGE_MAGIC=0x33524850, /* PHR3 */
    PROJECT_BYTES=P_STUDIO+STUDIO_COUNT
};
_Static_assert(P_PHRASE==4556 && P_BASS==4560 && PROJECT_BYTES==4564 && sizeof routes==96 && sizeof contours==36,
               "project layout changed");
static uint8_t project_work[PROJECT_BYTES] __attribute__((section(".pool")));
static bool project_full;

static void capture_project(uint8_t *raw)
{
    groove_encode(raw);
    memcpy(raw+SHAPE_START,step_shapes,sizeof step_shapes);
    memcpy(raw+P_ROUTES,(const void *)routes,sizeof routes);
    memcpy(raw+P_ENV,(const void *)contours,sizeof contours);
    memcpy(raw+P_CENTS,(const void *)cents,sizeof cents);
    memcpy(raw+P_MUTES,(const void *)scene_mutes,sizeof scene_mutes);
    memcpy(raw+P_STUDIO,(const void *)studio,STUDIO_COUNT);
}

/* Each tag describes 1..128 bytes. High bit set means implicit zeros.
 * Never truncate a dense project to fit flash. */
static bool project_pack(uint8_t *wire,const uint8_t *raw)
{
    unsigned src=0,dst=4;
    put32(wire,PROJECT_MAGIC);
    while(src<P_PHRASE){
        unsigned start=src;
        bool zeros=!raw[src] && src+1<P_PHRASE && !raw[src+1];
        do{
            ++src;
            if(src==P_PHRASE || src-start==128)break;
        }while(zeros?!raw[src]:(raw[src] || src+1==P_PHRASE || raw[src+1]));
        unsigned len=src-start;
        if(dst+1+(zeros?0:len)>GROOVE_RECORD)return false;
        wire[dst++]=(zeros?128u:0u)|(len-1);
        if(!zeros){memcpy(wire+dst,raw+start,len);dst+=len;}
    }
    /* Keep the original RLE stream byte-identical for unextended projects. */
    const bool arrangement=raw[P_PHRASE]>=4 || raw[P_BASS]>=4;
    const bool bass=arrangement || get32(raw+P_BASS)!=0;
    if(bass || get32(raw+P_PHRASE)){
        unsigned bytes=bass?8:4;
        if(dst+4+bytes>GROOVE_RECORD)return false;
        put32(wire+dst,arrangement?ARRANGE_MAGIC:bass?BASS_MAGIC:PHRASE_MAGIC);
        memcpy(wire+dst+4,raw+P_PHRASE,bytes);
        dst+=4+bytes;
    }
    memset(wire+dst,0,GROOVE_RECORD-dst);
    return true;
}
static bool project_unpack(uint8_t *raw,const uint8_t *wire)
{
    if(get32(wire)!=PROJECT_MAGIC)return false;
    unsigned src=4,dst=0;
    while(dst<P_PHRASE){
        if(src>=GROOVE_RECORD)return false;
        unsigned tag=wire[src++],len=(tag&127u)+1;
        if(dst+len>P_PHRASE)return false;
        if(tag&128u)memset(raw+dst,0,len);
        else{
            if(src+len>GROOVE_RECORD)return false;
            memcpy(raw+dst,wire+src,len);
            src+=len;
        }
        dst+=len;
    }
    memset(raw+P_PHRASE,0,PROJECT_BYTES-P_PHRASE);
    if(src<GROOVE_RECORD && wire[src]){
        if(src+8>GROOVE_RECORD)return false;
        unsigned tag=get32(wire+src);
        if(tag!=PHRASE_MAGIC && tag!=BASS_MAGIC && tag!=ARRANGE_MAGIC)return false;
        unsigned bytes=tag==PHRASE_MAGIC?4:8;
        if(src+4+bytes>GROOVE_RECORD || (tag!=ARRANGE_MAGIC && !get32(wire+src+bytes)))return false;
        memcpy(raw+P_PHRASE,wire+src+4,bytes);
        if((tag==ARRANGE_MAGIC)!=(raw[P_PHRASE]>=4 || raw[P_BASS]>=4))return false;
        src+=4+bytes;
    }
    while(src<GROOVE_RECORD)if(wire[src++])return false;
    return true;
}
static bool project_encode(uint8_t *wire)
{
    if(!project_mode){groove_encode(wire);return true;}
    capture_project(project_work);
    project_full=!project_pack(wire,project_work);
    return !project_full;
}
static bool project_apply(const uint8_t *raw,bool apply)
{
    if(!groove_decode(raw,GROOVE_RECORD,false) ||
       !valid_shapes(raw,raw[5],LIVE_CAP))return false;
    unsigned mask=0;
    for(unsigned i=0;i<24;i++){
        const uint8_t *r=raw+P_ROUTES+4*i;
        if(r[0]>=MOD_SOURCES || r[1]>=MOD_TARGETS || r[2]==128 ||
           !r[3] || r[3]>120)return false;
        if(r[0] && r[2])mask|=1u<<(i/4);
    }
    for(unsigned i=P_ENV;i<P_CENTS;i++)if(raw[i]>127)return false;
    for(unsigned i=P_CENTS;i<P_MUTES;i++)
        if((int8_t)raw[i]<-50 || (int8_t)raw[i]>50)return false;
    for(unsigned i=P_MUTES;i<P_STUDIO;i++)
        if(raw[i] && (raw[i]<64 || raw[i]>127))return false;
    for(unsigned i=0;i<STUDIO_COUNT;i++)if(raw[P_STUDIO+i]>studio_limit[i])return false;
    if(!apply)return true;
    if(!groove_decode(raw,GROOVE_RECORD,true))return false;
    memcpy(step_shapes,raw+SHAPE_START,sizeof step_shapes);
    mod_mask=0;
    memcpy((void *)routes,raw+P_ROUTES,sizeof routes);
    memcpy((void *)contours,raw+P_ENV,sizeof contours);
    memcpy((void *)cents,raw+P_CENTS,sizeof cents);
    memcpy((void *)scene_mutes,raw+P_MUTES,sizeof scene_mutes);
    memcpy((void *)studio,raw+P_STUDIO,STUDIO_COUNT);
    mod_mask=mask;
    project_mode=live_expand=true;
    project_full=false;
    return true;
}
static bool project_load(const uint8_t *wire,unsigned n,bool apply)
{
    if(n==GROOVE_RECORD && get32(wire)==PROJECT_MAGIC)
        return project_unpack(project_work,wire) && project_apply(project_work,apply);
    if(!groove_decode(wire,n,apply))return false;
    if(apply && project_mode){
        project_mode=project_full=live_expand=false;
        mod_mask=0;
        memset((void *)studio,0,sizeof studio);
        memset((void *)routes,0,sizeof routes);
        memset((void *)cents,0,sizeof cents);
        memset((void *)scene_mutes,0,sizeof scene_mutes);
        mod_defaults();
    }
    return true;
}
