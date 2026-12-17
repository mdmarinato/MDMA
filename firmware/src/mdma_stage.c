/* Fixed-point projection of the stable updateStage function. One update per 128 samples. */
static int stage_limit(int value, int lo, int hi)
{
    return value < lo ? lo : value > hi ? hi : value;
}

static int path_noise(unsigned phase,unsigned seed)
{
    const unsigned cell=phase>>28;
    const int a=(int)(pattern_hash(seed+cell)>>16)-32768;
    const int b=(int)(pattern_hash(seed+((cell+1)&15))>>16)-32768;
    const int t=(phase>>16)&4095;
    return a+(b-a)*t/4096;
}
static void stage_update(uint32_t beat8, unsigned moving)
{
    const unsigned path=studio[XY_PATH];
    if(path){
        const uint32_t ph=beat8*(1+studio[XY_SPEED]);
        const int size=studio[XY_SIZE]?studio[XY_SIZE]:48;
        int x=lead_sin(ph),y=lead_sin(ph+0x40000000u);
        if(path==2)y/=2;
        if(path==3)y=0;
        if(path==4){x=path_noise(ph,107);y=path_noise(ph,61);}
        if(path==5){x=lead_sin(ph*2u);y=lead_sin(ph*3u);}
        const unsigned xdest[]={1,2,4,5},ydest[]={2,1,4,5};
        for(unsigned l=0;l<LAYER_COUNT;++l){
            uint32_t strip[]={mix_controls[l],fx_controls[l]};
            if(moving&(1u<<l)){
                strip_add(strip,xdest[studio[XY_X]],x*size/65536);
                strip_add(strip,ydest[studio[XY_Y]],y*size/65536);
                strip_add(strip,4,(x+y)*studio[XY_SEND]/131072);
            }
            stage_mix[l]=strip[0];stage_fx[l]=strip[1];
        }
        return;
    }
    const uint32_t beat = beat8 * 8u;
    const int s = lead_sin(beat), c8 = lead_sin(beat8 + 0x40000000u);
    const int s8 = lead_sin(beat8), half = lead_sin(beat8 * 4u);
    const int pluck = mix_tanh[(half < 0 ? -half : half) >> 8] * (half < 0 ? -1 : 1);
    const int ghost = lead_sin((uint32_t)(ghost_time_q24 * 293719u >> 16)) *
        lead_sin((uint32_t)(ghost_time_q24 * 133509u >> 16) + 1757307100u) >> 15;
    /* Coordinates in 1/128 control units, rounded at the mixer boundary. */
    const int dx[] = {s*576/32768, s8*320/32768, pluck*1536/32768,
                      ghost*1920/32768, c8*2048/32768, stage_spark_side*3200};
    const int presence = stage_spark_len ? (int)(stage_spark_remaining*100u/stage_spark_len) : 0;
    const int dy[] = {lead_sin(beat*2u+0x40000000u)*448/32768, c8*896/32768,
                      (s>0?s:0)*768/32768, ((int)ghost_auto_q15-16384)*1792/32768,
                      s8*1536/32768, stage_spark_side*presence*1280/100};
    for (unsigned l=0;l<LAYER_COUNT;++l) {
        const uint32_t base=mix_controls[l], fx=fx_controls[l];
        const int pan=base>>8&127, filter=base>>16&127;
        const int range=stage_limit((filter>64?filter-64:64-filter)*80,0,1280);
        const int live=moving>>l&1u;
        const int x=stage_limit(pan*100 + live*dx[l],0,12700);
        const int y=stage_limit(filter*100 + live*stage_limit(dy[l],-range,range),0,12700);
        stage_mix[l]=(base&0xff0000ffu) | (uint32_t)((x+50)/100)<<8 | (uint32_t)((y+50)/100)<<16;
        const int nx=(x-6400)/64, ny=(y-6400)/64;
        const int ambience=l==3||l==4?100:45, weight=l==5&&live?presence:100;
        const int mods[]={((55*nx+25*ny)*ambience/100), -55*nx+15*ny,
                          ((40*ny+20*(live*dx[l]/128))*ambience/100)};
        uint32_t scaled=fx&0xff000000u;
        for(unsigned k=0;k<3;++k) {
            int level=(int)(fx>>(8*k)&127);
            level=stage_limit(level*(10000+mods[k]*weight/100)/10000,0,127);
            scaled|=(unsigned)level<<(8*k);
        }
        stage_fx[l]=scaled;
    }
}
