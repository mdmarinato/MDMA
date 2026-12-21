/* A one-shot export of the live USB format into the authenticated
 * client's own buffer. Do not borrow the USB transfer or read flash. */
int hub_snapshot(uint8_t *dst,unsigned capacity)
{
    if(capacity<GROOVE_RECORD+4 || safe_boot || qa_save_pending ||
       mdma_store_pending(&groove_store) || !project_encode(dst))return 0;
    uint32_t crc=mdma_crc32(dst,GROOVE_RECORD);
    for(unsigned i=0;i<4;i++)dst[GROOVE_RECORD+i]=(uint8_t)(crc>>(8*i));
    return GROOVE_RECORD+4;
}

/* USB MIDI System Exclusive, noncommercial ID. Transfers are staged in RAM. */
static int mdma_backup_service(void)
{
    const uint8_t *msg;
    uint32_t n;
    if(!ota_frame_get(&msg,&n))return false;
#ifdef MDMA_TARGET
    if(access_request(msg,n)){ota_frame_done();return true;}
#endif
    if(n<6||msg[0]!=0x7d||msg[1]!=77||msg[2]!=68||msg[3]!=77||msg[4]!=65)return false;
    static uint8_t snapshot[GROOVE_RECORD];
    static unsigned offset,last_ms,session;
    if(fm1_ms-last_ms>30000)session=0;
    const unsigned op=msg[5];
    unsigned at=n>=8?(unsigned)msg[6]+((unsigned)msg[7]<<7):0;
    uint8_t reply[160]={0xf0,0x7d,77,68,77,65,0,0,0,0};
    unsigned size=10,status=0;
    reply[6]=(uint8_t)op;reply[8]=at&127;reply[9]=(at>>7)&127;
    if(safe_boot)status=1;
    else if((op==1 || op==7) && n==6){
        /* Op 1 captures live edits. Op 7 reads exactly what was committed,
         * including the legacy signature while conversion is pending. */
        uint32_t length=0;
        bool valid=op==1?project_encode(snapshot):
            groove_save_ready && quiet() && !fm1_in.notes && !qa_save_pending &&
            !mdma_store_pending(&groove_store) &&
            mdma_store_load(&groove_store,0,snapshot,sizeof snapshot,&length) &&
            length==GROOVE_RECORD && project_load(snapshot,length,false);
        session=valid?1:0;
        if(!valid)status=1;
        else{
            reply[size++]=GROOVE_RECORD&127;reply[size++]=(GROOVE_RECORD>>7)&127;
            uint32_t crc=mdma_crc32(snapshot,GROOVE_RECORD);
            for(unsigned k=0;k<5;++k)reply[size++]=(crc>>(7*k))&127;
        }
    }else if(op==2 && n==8 && session==1 && at<GROOVE_RECORD){
        unsigned len=GROOVE_RECORD-at;if(len>64)len=64;
        for(unsigned k=0;k<len;k++){
            reply[size++]=snapshot[at+k]&127;
            reply[size++]=snapshot[at+k]>>7;
        }
    }else if(op==3 && n==6 && !qa_save_pending && quiet()){
        session=2;offset=0;
    }else if(op==4 && n>8 && n<=136 && !((n-8)&1) && session==2 && at==offset && at+(n-8)/2<=GROOVE_RECORD){
        for(unsigned k=8;k<n;k+=2)if(msg[k+1]>1)status=1;
        if(!status)for(unsigned k=8;k<n;k+=2)snapshot[offset++]=msg[k]|(msg[k+1]<<7);
    }else if(op==5 && n==11 && session==2 && offset==GROOVE_RECORD){
        uint32_t crc=0;
        for(unsigned k=0;k<5;++k)crc|=(uint32_t)msg[6+k]<<(7*k);
        if(msg[10]>15||!groove_save_ready||!quiet()||mdma_store_pending(&groove_store)||mdma_crc32(snapshot,offset)!=crc)status=1;
        else if(request_city_write(0,snapshot,offset)){
            restore_pending=true;restore_failed=false;
            qa_save_pending=true;panel_show();session=3;
        }else status=1;
    }else if(op==6 && n==6){
        if(session!=3)status=1;
        else if(mdma_store_pending(&groove_store))status=2;
        else if(!groove_save_ready || restore_failed)status=1;
    }else status=1;
    last_ms=fm1_ms;
    ota_frame_done();
    reply[7]=(uint8_t)status;reply[size++]=0xf7;
    ota_wire_send(reply,size);
    return true;
}
