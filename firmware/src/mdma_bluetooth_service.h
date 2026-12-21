// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/* Included after the FM-1 receiver or the host radio fixture. */
static volatile uint8_t bt_enabled;
static uint32_t pairing_at;
/* The receiver knows addresses, not phone names. Show only a short suffix.
 * Pairing keys and addresses never leave the receiver. */
int mdma_bt_device(unsigned index,char id[5])
{
    if(index>=4 || index>=bta.nmem || !bta.mem[index].bonded)return 0;
    static const char digits[]="0123456789ABCDEF";
    for(unsigned i=0;i<2;i++){
        unsigned b=bta.mem[index].addr[1-i];
        id[2*i]=digits[b>>4];
        id[2*i+1]=digits[b&15];
    }
    id[4]=0;
    return 1;
}
int mdma_bt_enable(int on)
{
    if(!on){
        bt_enabled=0;
        if(own_bta_attached)plat_bt_receiver_on(0);
        return 0;
    }
    if(bt_enabled)return 0;
    if(brl.closing)return -1;
    /* Wi-Fi and the receiver share rf_share.h and the WLC tables.
     * Changing Classic roles must never reassign a live baseband. */
#if MDMA_BT_TX
    if(mdma_source_busy())return -1;
#endif
#if MDMA_BLE
    if(mdma_ble_enabled())return -1;
#endif
    if(!mdma_radio_power_ready())return -2;
    plat_bt_receiver_codecs(1);
    if(plat_bt_receiver_on(1)){
        plat_bt_receiver_on(0);
        return -1;
    }
    bt_enabled=1;
    return 0;
}
void mdma_bt_pair(int on)
{
    if(!bt_enabled || (on && mdma_bt_connected()))return;
    if(on)pairing_at=plat_ms();
    plat_bt_receiver_pair(on);
}
unsigned mdma_bt_seconds(void)
{
    uint32_t elapsed=plat_ms()-pairing_at;
    return mdma_bt_pairing() && elapsed<60000u?60u-elapsed/1000u:0;
}
int mdma_bt_connected(void){return plat_bt_receiver_connected();}
int mdma_bt_pairing(void){return bt_enabled && !mdma_bt_connected() && plat_bt_receiver_pairing();}
int mdma_bt_busy(void){return bt_enabled || brl.closing;}
int mdma_bt_enabled(void){return bt_enabled;}
const char *mdma_bt_status(void)
{
    if(brl.closing)return "CLOSING";
    if(!bt_enabled)return "OFF";
    if(plat_bt_receiver_connected())return "CONNECTED";
    if(mdma_bt_pairing())return "PAIRING";
    return "READY";
}
void mdma_bt_poll(void)
{
    if(!own_bta_attached)return;
    bti_poll();
    own_bta_poll();
    if(bt_enabled && plat_bt_receiver_pairing() &&
       (mdma_bt_connected() || plat_ms()-pairing_at>=60000u))mdma_bt_pair(0);
}

#ifdef MDMA_BT_INPUT_LABS
/* Mixer-clock observer. A gap terminates the current take. */
extern void mdma_bt_input_frame(unsigned valid,int16_t l,int16_t r);
#endif

/* Single-core IRQ budget: interpolate stereo at the actual input clock,
 * with the receiver's occupancy servo. Half-scale leaves room for the synth. */
void mdma_bt_mix(int32_t *out,uint32_t n)
{
#ifdef MDMA_BT_INPUT_LABS
    if(!bt_enabled && n)mdma_bt_input_frame(0,0,0);
#endif
    if(!bt_enabled)return;
    uint32_t r=btr_r,w=btr_w;
    if(!btr_primed){
#ifdef MDMA_BT_INPUT_LABS
        if(w-r<BTR_TARGET && n)mdma_bt_input_frame(0,0,0);
#endif
        if(w-r<BTR_TARGET)return;
        btr_primed=1;
    }
    int32_t err=((int32_t)(w-r)-(int32_t)BTR_TARGET)/16;
    if(err>66)err=66;
    if(err< -66)err=-66;
    btr_servo+=(err*256-btr_servo)/32;
    uint32_t step=(btr_rate==48000?71332:65536)+btr_servo/256;
    while(n--){
        /* Discard only the orphan from this snapshot after a real underrun. */
#ifdef MDMA_BT_INPUT_LABS
        if(w-r<2)mdma_bt_input_frame(0,0,0);
#endif
        if(w-r<2){r=w;btr_primed=0;btr_phase=0;break;}
        const int16_t *a=btr_pcm[r&(BTR_RING-1)],*b=btr_pcm[(r+1)&(BTR_RING-1)];
        int32_t t=btr_phase>>1;
#ifdef MDMA_BT_INPUT_LABS
        int16_t pcm[2];
        for(unsigned ch=0;ch<2;ch++){
            int32_t value=a[ch]*(32768-t)+b[ch]*t;
            pcm[ch]=(int16_t)(value>>15);
            *out++ += value>>16;
        }
        mdma_bt_input_frame(1,pcm[0],pcm[1]);
#else
        for(unsigned ch=0;ch<2;ch++)
            *out++ += (a[ch]*(32768-t)+b[ch]*t)>>16;
#endif
        btr_phase+=step;
        r+=btr_phase>>16;
        btr_phase&=65535;
    }
    RING_PUBLISH();
    btr_r=r;
}
