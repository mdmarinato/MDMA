/* SPDX-License-Identifier: GPL-3.0-only */
/* Opt-in USB performance telemetry; no audio data, renderer or MIDI echo. */
#pragma once
enum { VISUAL_INTERVAL=50, VISUAL_LEASE=4000, VISUAL_PACKET_SIZE=20 };
typedef struct {
    uint32_t keep,at;
    uint8_t token;
    bool active;
} VisualSignal;
typedef struct {
    uint32_t frame;
    unsigned city,scene,bpm,step,peak;
    bool running,step_valid,peak_valid;
} VisualSnapshot;

/* Receive only the interior of a USB SysEx, after F0 and before F7. */
static bool visual_request(VisualSignal *s,const uint8_t *p,unsigned n,uint32_t now)
{
    if(n<3 || p[0]!=0x7d || p[1]!='V' || p[2]!='S')return false;
    if(n!=6 || p[4]!=1 || !p[5] || p[5]>127)return true;
    if(p[3]==0){
        /* A repeated HELLO renews without defeating the send rate limit. */
        if(!s->active || now-s->keep>=VISUAL_LEASE)s->at=now-VISUAL_INTERVAL;
        s->token=p[5];s->keep=now;s->active=true;
    }else if(s->active && s->token==p[5]){
        if(p[3]==3)s->active=false;
        else if(p[3]==4 && now-s->keep<VISUAL_LEASE)s->keep=now;
    }
    return true;
}

static bool visual_due(VisualSignal *s,uint32_t now,bool connected,bool hidden)
{
    if(!connected || now-s->keep>=VISUAL_LEASE)s->active=false;
    if(!s->active || hidden || now-s->at<VISUAL_INTERVAL)return false;
    /* A busy queue drops this snapshot; never collect a backlog. */
    s->at=now;
    return true;
}

static void visual_encode(uint8_t p[VISUAL_PACKET_SIZE],uint8_t token,VisualSnapshot v)
{
    p[0]=0xf0;p[1]=0x7d;p[2]='V';p[3]='S';p[4]=1;p[5]=1;p[6]=token;
    for(unsigned i=0;i<5;i++){p[7+i]=v.frame&127u;v.frame>>=7;}
    p[12]=v.city<=127?v.city:127;
    p[13]=v.scene&3u;
    if(v.bpm>240)v.bpm=240;
    p[14]=v.bpm&127u;p[15]=v.bpm>>7;
    p[16]=(v.running?1u:0u)|(v.running && v.step_valid?2u:0u)|(v.peak_valid?4u:0u);
    p[17]=(p[16]&2u)?v.step&15u:0;
    p[18]=v.peak_valid?(v.peak>=32768u?127u:(v.peak*127u)/32768u):0;
    p[19]=0xf7;
}
