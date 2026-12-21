/* SPDX-License-Identifier: GPL-3.0-only */
static void monitor_line(unsigned row,const char *name,uint32_t value,uint16_t ink)
{
    char text[12];
    int y=69+24*row;
    panel_row(y,21,false,ink);
    panel_text(14,y+12,1,C_WHITE,ALIGN_LEFT,name);
    panel_uint(text,value);
    panel_text(224,y+12,1,ink,ALIGN_RIGHT,text);
}

static void panel_monitor(uint16_t ink)
{
    static const char *const inputs[]={"USB","TRS","BLE"};
    static const char *const views[]={"CLOCK","SYNC","TRAFFIC","NOTES","HELD KEYS"};
    MidiMonitor *m=&monitors[monitor_port];
    unsigned sources=0;
    for(unsigned i=0;i<MON_PORTS;i++)
        if(monitors[i].ticking && fm1_ms-monitors[i].tick_at<=500)++sources;
    panel_header("MIDI",ink);
    panel_text(14,57,1,ink,ALIGN_LEFT,inputs[monitor_port]);
    panel_text(114,57,1,C_WHITE,ALIGN_CENTER,views[monitor_view]);
    panel_text(225,57,1,m->lost?ALERT:ink,ALIGN_RIGHT,
               m->lost?"LOST":m->running?"RUN":m->ticking && fm1_ms-m->tick_at<=500?"TICKS":"IDLE");
    switch(monitor_view){
    case MON_CLOCK:
        monitor_line(0,"TEMPO BPM",m->period_q8 && fm1_ms-m->tick_at<=500?640000u/m->period_q8:0,ink);
        monitor_line(1,"MEAN JITTER MS",m->intervals?m->deviation/m->intervals:0,ink);
        monitor_line(2,"PEAK JITTER MS",m->jitter,ink);
        monitor_line(3,"LONGEST GAP MS",m->max_gap,ink);
        monitor_line(4,"LATE TICKS",m->late,ink);
        monitor_line(5,"EARLY TICKS",m->early,ink);
        break;
    case MON_SYNC:
        monitor_line(0,"CLOCK SOURCES",sources,sources>1?ALERT:ink);
        monitor_line(1,"CLOCK TICKS",m->clocks,ink);
        monitor_line(2,"START / CONTINUE",m->starts,ink);
        monitor_line(3,"STOP",m->stops,ink);
        monitor_line(4,"REPEATED STATE",m->transport_errors,ink);
        monitor_line(5,"TIMEOUTS",m->timeouts,ink);
        break;
    case MON_TRAFFIC:
        monitor_line(0,"MESSAGES",m->messages,ink);
        monitor_line(1,"REPEATS IN 2 MS",m->repeats,ink);
        monitor_line(2,"INVALID DATA",m->invalid,ink);
        monitor_line(3,"PEAK PER 10 MS",m->peak,ink);
        monitor_line(4,"BURSTS OF 16+",m->bursts,ink);
        if(monitor_port==2)monitor_line(5,"QUEUE OVERFLOWS",mdma_ble_overflows()-m->overflow_base,ink);
        else panel_text(120,201,1,PANEL_OFF,ALIGN_CENTER,"QUEUE DEPTH UNKNOWN");
        break;
    case MON_NOTES:
        monitor_line(0,"ACTIVE KEYS",m->active,ink);
        monitor_line(1,"RETRIGGERS",m->retriggers,ink);
        monitor_line(2,"UNMATCHED OFF",m->unmatched,ink);
        monitor_line(3,"RESET MESSAGES",m->clearing,ink);
        monitor_line(4,"LAST CHANNEL",m->last?1+(m->last&15):0,ink);
        monitor_line(5,"LAST STATUS",m->last&255,ink);
        break;
    case MON_HELD:{
        unsigned count=0,first=0;
        for(unsigned j=0;j<256;j++){
            unsigned bits=long_notes[monitor_port][j]&m->held[j]&m->previous[j];
            for(unsigned k=0;bits;k++,bits>>=1)if(bits&1){
                if(!count)first=j*8+k;
                count++;
            }
        }
        monitor_line(0,"ACTIVE KEYS",m->active,ink);
        monitor_line(1,"HELD 8+ SECONDS",count,ink);
        if(count){
            monitor_line(2,"FIRST CHANNEL",1+(first>>7),ink);
            monitor_line(3,"NOTE NUMBER",first&127,ink);
        }
        panel_text(120,196,1,PANEL_OFF,ALIGN_CENTER,"A LONG NOTE CAN BE INTENTIONAL");
        break;
    }}
    panel_hint("SELECT VIEW  KNOB 1 PORT  ENV RESET",PANEL_OFF);
}
