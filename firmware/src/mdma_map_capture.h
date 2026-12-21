/* SPDX-License-Identifier: GPL-3.0-only */
/* USB MIDI MAP capture, protocol MP/1. This observer does not change the
 * sound or retain takes on the instrument. It sends only on subscription. */
enum { MAP_FIELDS=92, MAP_INTERVAL=50, MAP_LEASE=4000 };
static struct {
    uint32_t keep,at;
    uint8_t token,prev[MAP_FIELDS];
    bool active,full;
} map_capture;

static void map_record_state(uint8_t *v);
#ifndef MDMA_TARGET
static volatile uint32_t mdma_audio_frame;
#endif

static bool map_request(const uint8_t *p,unsigned n)
{
    if(n<3 || p[0]!=0x7d || p[1]!='M' || p[2]!='P')return false;
    if(n!=5 || !p[4] || p[4]>127)return true;
    if(!p[3]){
        map_capture.active=map_capture.full=true;
        map_capture.token=p[4];
        map_capture.keep=fm1_ms;
        map_capture.at=fm1_ms-MAP_INTERVAL;
    }else if(map_capture.active && p[4]==map_capture.token){
        if(p[3]==3)map_capture.active=false;
        if(p[3]==4)map_capture.keep=fm1_ms;
    }
    return true;
}

static bool map_send(bool connected,bool hidden)
{
    if(!map_capture.active)return false;
    if(!connected || fm1_ms-map_capture.keep>=MAP_LEASE){
        map_capture.active=false;
        return false;
    }
    if(hidden){map_capture.full=true;return false;}
    if(fm1_ms-map_capture.at<MAP_INTERVAL)return false;
    map_capture.at=fm1_ms;
    uint8_t values[MAP_FIELDS]={0};
    /* Latch at the end of the most recently rendered audio block. This
     * is a consistent device clock, not a measurement of USB latency. */
#ifdef MDMA_TARGET
    uint32_t mask=plat_lock();
#endif
    uint32_t clock=mdma_audio_frame;
    map_record_state(values);
#ifdef MDMA_TARGET
    plat_unlock(mask);
#endif
    uint8_t msg[MAP_FIELDS+12]={0xf0,0x7d,'M','P',2,map_capture.token};
    unsigned n=11,changes=0;
    for(unsigned i=0;i<5;i++){msg[6+i]=clock&127u;clock>>=7;}
    if(!map_capture.full){
        for(unsigned i=0;i<MAP_FIELDS;i++)if(values[i]!=map_capture.prev[i]){
            if(changes==MAP_FIELDS/2){map_capture.full=true;break;}
            msg[n++]=i;msg[n++]=values[i];
            ++changes;
        }
        if(!changes)return false;
    }
    if(map_capture.full){
        msg[4]=1;
        memcpy(msg+11,values,MAP_FIELDS);
        n=11+MAP_FIELDS;
    }
    msg[n++]=0xf7;
    if(!access_send(msg,n))return false;
    memcpy(map_capture.prev,values,MAP_FIELDS);
    map_capture.full=false;
    return true;
}
