/* SPDX-License-Identifier: GPL-3.0-only */
#include "ingest.h"
#include <assert.h>
#include <stdio.h>
static const char header[]="HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n\r\n";
static RadioIngest r;
static unsigned char payload[RI_CAP*3],out[RI_CAP];
int main(void)
{
    for(size_t i=0;i<sizeof payload;i++)payload[i]=(unsigned char)(i*13u+(i>>8));
    uint32_t epoch=ri_begin(&r);
    assert(ri_feed(&r,epoch,(const uint8_t *)header,sizeof header-1)==sizeof header-1);
    size_t sent=ri_feed(&r,epoch,payload,sizeof payload),taken=0;
    assert(sent==RI_CAP&&r.used==RI_CAP);
    assert(!ri_feed(&r,epoch,payload+sent,1));
    while(taken<sizeof payload){
        size_t got=ri_peek(&r,epoch,out,997);
        assert(got&&memcmp(payload+taken,out,got)==0);
        assert(ri_peek(&r,epoch,out,got)==got&&memcmp(payload+taken,out,got)==0);
        assert(ri_consume(&r,epoch,got));
        taken+=got;sent+=ri_feed(&r,epoch,payload+sent,sizeof payload-sent);
    }
    assert(sent==sizeof payload&&r.used==0&&ri_eof(&r,epoch));
    assert(!ri_consume(&r,epoch,1));
    ri_stop(&r);assert(!ri_feed(&r,epoch,payload,1)&&!ri_peek(&r,epoch,out,1));
    uint32_t next=ri_begin(&r);assert(next!=epoch&&!ri_feed(&r,epoch,payload,1));
    assert(ri_feed(&r,next,(const uint8_t *)header,sizeof header-1)==sizeof header-1);
    assert(ri_feed(&r,next,payload,99)==99);
    assert(!ri_consume(&r,epoch,1)&&!ri_eof(&r,epoch));
    assert(ri_peek(&r,next,out,99)==99&&memcmp(payload,out,99)==0);
    ri_stop(&r);next=ri_begin(&r);
    const char invalid[]="HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: 10\r\n\r\nx";
    assert(ri_feed(&r,next,(const uint8_t *)invalid,sizeof invalid-1)==sizeof invalid-1);
    assert(r.used==1&&!ri_eof(&r,next)&&r.used==0&&r.http.state==RH_ERROR);
    printf("compressed ring: wrap, backpressure, repeated peek, stale generation, truncation passed (%zu bytes)\n",sizeof r);
    return 0;
}
