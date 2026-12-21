// SPDX-License-Identifier: GPL-3.0-only
/* FM-1 Classic receiver. The radio stack owns no application, storage or audio
 * callback. Bond data is session-local and never written into synth projects. */
#define MDMA_RADIO 1
#define FM1B_BLE 1
#define FM1B_BLE_OWN 1
#define FM1B_BT_AUDIO 1
#define APP_BT_RECEIVER
#define BLE_DIAG 0
#include "mdma_bluetooth.h"
#include "plat.h"
#define fm1_crash bt_crash
#define fm1_crash_ctx bt_crash_ctx
#define fm1_fault_c bt_fault_c
#include "fm1_time.h"
#include "fm1_irq.h"
#include "fm1_sys.h"
/* The synth supplies all exception vectors. The unused secondary HAL
 * fault entry is isolated and garbage-collected at link time. */
static void fm1_fault(const fm1_crash_t *crash){(void)crash;fm1_core_reset();}
#include "fm1_guard.h"
#include "fm1_ble.h"
#define BLE_DEVICE_NAME "MDMA-"
#define BLE_NAME_SEP ""
#define BLE_API static
#define BLE_LL_ENC 1
#define BLE_SMP_LEGACY 1
#include "ble_vm.h"
#include "ble_util.h"
#include <stddef.h>
extern void *memset(void *,int,size_t);
extern void *memcpy(void *,const void *,size_t);
static void str_cpy(char *d,const char *s,unsigned n){if(n){while(--n && *s)*d++=*s++;*d=0;}}
static char *put_dec(char *d,unsigned v){if(v>=10)d=put_dec(d,v/10);*d++=(char)(48+v%10);return d;}
/* The optional VM path is unused. RF calibration runs on first use. */
#define flash_ok 0
#define st_read(...) 0
#include "mdma_radio_power.h"
#include "rf_share.h"
#define fm1_ms plat_ms()
#define irq_save plat_lock
#define irq_restore plat_unlock
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
static void shim_log(const char *s){(void)s;}
static const struct ble_rf_trims OWN_TRIMS = {{11,11},{1,7,4,7,11,1,7},{0},{0}};
static struct {
    uint8_t bta_own[6],bta_own_set,bta_nmem,bta_mem[4*40];
} own;
static uint8_t own_dirty,own_bta_attached,ba_live;
int plat_ble_radio(void){return rfs_is_up()?BLE_READY:BLE_OFF;}
void plat_ble_start(void){
    fm1_rf_cal_on=1;
    rfs_rf_up(OWN_TRIMS.x106,OWN_TRIMS.x107,OWN_TRIMS.x108,OWN_TRIMS.x187);
}
void mdma_radio_random(uint8_t *out,uint8_t n){
    while(n){
        uint32_t x=fm1_ble_rng32();
        for(unsigned k=0;k<4 && n;k++,n--,x>>=8)*out++=(uint8_t)x;
    }
}
#include "mdma_ble_driver.h"
#define ble_start plat_ble_start
uint32_t mdma_wifi_iq(const uint8_t *x187){return fm1_rf_cal_wifi_iq(x187);}
void mdma_wifi_bbp(uint32_t w,uint32_t entry,uint32_t v){fm1_bbp_win_wr(w,entry,v);}
/* The upstream ring is consumed by our single-core IRQ below. */
static int16_t btr_pcm[8192][2] PLAT_POOL __attribute__((aligned(4)));
#include "bt_own_audio.c"
#if MDMA_BT_TX
#include "mdma_bluetooth_tx.h"
#endif
#include "mdma_bluetooth_service.h"

#if MDMA_BT_TX
/* Both Classic roles need a baseband window, but the RF is initialized
 * only once, in this translation unit, including after switching roles. */
int mdma_bt_le_br(uint32_t base,uint32_t size){return rfs_le_br(base,size);}
void *mdma_bt_loan(void)
{
    if(mdma_bt_busy() || bti_busy())return 0;
    fm1_br_irqs_hold(1);
    bti.bredr_up=0; /* Next receiver claim must restore its own DMA table. */
    own_bta_attached=0;
    btr_r=btr_w;
    btr_primed=0;
    btr_phase=0;
    return btr_pcm;
}
#endif
