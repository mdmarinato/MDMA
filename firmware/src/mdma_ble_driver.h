// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/* FM-1 peripheral only. Use the same BLE controller, RF owner and priority
 * as fm1-base/device/bt_own.c. Advertising is opt-in, independent of Wi-Fi. */
#define MDMA_BLE 1
#include "mdma_ble.h"
#include "mdma_ble_input.h"
#if MDMA_BLE_INTEROP_LAB
#include "mdma_ble_output.h"
#endif
#if MDMA_BT_TX
#include "mdma_bluetooth_tx.h"
#endif
#include "ble_stack.c"
static uint8_t le_started,le_active;
static volatile uint8_t le_link;
#if MDMA_BLE_INTEROP_LAB
BLE_API int ble_app_midi_peek(uint32_t *pkt,uint32_t *ms){return le_tx_peek(pkt,ms);}
BLE_API void ble_app_midi_pop(void){le_tx_pop();}
void mdma_ble_note(uint8_t st,uint8_t note,uint8_t velocity)
{
    if(!le_active || !le_tx_ready)return;
    uint32_t mask=plat_lock();
    le_tx_note(st,note,velocity,plat_ms());
    plat_unlock(mask);
}
void mdma_ble_volume(unsigned layer,uint8_t level)
{
    uint32_t mask=plat_lock();
    if(le_active)le_tx_volume(layer,level,plat_ms());
    plat_unlock(mask);
}
int mdma_ble_tx_ready(void){return le_active && le_tx_ready;}
uint32_t mdma_ble_tx_epoch(void){return le_tx_epoch;}
int mdma_ble_realtime(uint8_t st,uint32_t ms)
{
    uint32_t mask=plat_lock();
    const int ok=le_active && le_tx_send(st,0,0,ms);
    plat_unlock(mask);
    return ok;
}
void mdma_ble_clock_abort(void)
{
    const uint32_t mask=plat_lock();
    if(le_active && le_tx_ready)le_tx_panic(plat_ms());
    plat_unlock(mask);
}
#else
BLE_API int ble_app_midi_peek(uint32_t *pkt,uint32_t *ms){(void)pkt;(void)ms;return 0;}
BLE_API void ble_app_midi_pop(void){}
#endif
BLE_API void ble_app_midi_in(uint32_t pkt,uint16_t ts,uint16_t last)
{
    (void)ts;(void)last;
    if(le_link)le_receive(pkt);
}
BLE_API void ble_app_state(void)
{
    le_link=ble_connected();
#if MDMA_BLE_INTEROP_LAB
    le_tx_state(ble_midi_ready());
#endif
    if(!le_link)le_abort();
}
#if BLE_SMP_LEGACY
BLE_API void ble_app_bond(const uint8_t rand[8],uint16_t ediv,const uint8_t ltk[16])
{(void)rand;(void)ediv;(void)ltk;}
BLE_API void ble_app_peer_id(const uint8_t irk[16],const uint8_t addr[6],uint8_t random)
{(void)irk;(void)addr;(void)random;}
#endif
int mdma_ble_enabled(void){return le_active;}
int mdma_ble_connected(void){return le_active && le_link;}
int mdma_ble_enable(int on)
{
    if(le_active==!!on)return 0;
    if(on){
        if(mdma_bt_busy())return -1;
#if MDMA_BT_TX
        if(mdma_source_busy())return -1;
#endif
        if(!mdma_radio_power_ready())return -2;
        plat_ble_start();
        if(!le_started){
            uint8_t addr[6];
            mdma_radio_random(addr,6);
            addr[5]|=0xc0;
            ble_init(addr,1);
            uint32_t mask=plat_lock();
            fm1_guard_unlock_top();
            fm1_ble_irq_attach(BLE_HW_IRQ_PRIO);
            fm1_ble_irqs_hold(1);
            fm1_guard_lock_top();
            plat_unlock(mask);
            ble_hw_wl82_start(&OWN_TRIMS);
            le_started=1;
        }
    }
    fm1_ble_irqs_hold(1);
    ble_enable(on);
    le_active=!!on;
#if MDMA_BLE_INTEROP_LAB
    if(!on){le_link=0;le_tx_state(0);le_abort();}
#else
    if(!on){le_link=0;le_abort();}
#endif
    fm1_ble_irqs_hold(0);
    return 0;
}
void plat_ble_enable(int on){(void)mdma_ble_enable(on);}
