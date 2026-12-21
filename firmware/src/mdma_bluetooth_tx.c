// SPDX-License-Identifier: GPL-3.0-only
/* A2DP source driver. Its vectors replace the receiver's only after the
 * foreground has checked that both Classic links are idle. */
#define MDMA_RADIO 1
#define FM1B_BLE 1
#define FM1B_BLE_OWN 1
#define FM1B_BT_AUDIO 1
#define FM1B_BTA_MEM 1
#define BLE_DIAG 0
#include "mdma_bluetooth_tx.h"
#include "plat.h"
#define fm1_crash tx_crash
#define fm1_crash_ctx tx_crash_ctx
#define fm1_fault_c tx_fault_c
#include "fm1_time.h"
#include "fm1_irq.h"
#include "fm1_sys.h"
static void fm1_fault(const fm1_crash_t *crash){(void)crash;fm1_core_reset();}
#include "fm1_guard.h"
#include "fm1_ble.h"
#include "ble_vm.h"
#include "ble_util.h"
#include <stddef.h>
extern void *memset(void *,int,size_t);
extern void *memcpy(void *,const void *,size_t);
static void str_cpy(char *d,const char *s,unsigned n){if(n){while(--n && *s)*d++=*s++;*d=0;}}
static char *put_dec(char *d,unsigned v){if(v>=10)d=put_dec(d,v/10);*d++=(char)(48+v%10);return d;}
#define flash_ok 0
#define st_read(...) 0
#define fm1_ms plat_ms()
#define irq_save plat_lock
#define irq_restore plat_unlock
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
static void shim_log(const char *s){(void)s;}
static const struct ble_rf_trims OWN_TRIMS = {{11,11},{1,7,4,7,11,1,7},{0},{0}};
static struct {
    uint8_t bta_own[6],bta_own_set,bta_nmem,bta_mem[4*40];
} own;
static uint8_t own_dirty,own_bta_attached;
extern void plat_ble_start(void);
extern int mdma_radio_power_ready(void);
extern void *mdma_bt_loan(void);
extern int mdma_bt_le_br(uint32_t base,uint32_t size);
/* Use the same RF state and LE baseband owner as the receiver. */
#define FELUCCA_RF_SHARE_H
#define rfs_is_up() (plat_ble_radio()!=BLE_OFF)
#define rfs_rf_up(a,b,c,d) plat_ble_start()
#define rfs_le_br mdma_bt_le_br
#define ble_start plat_ble_start
#define ble_state plat_ble_radio()
#define HALF_FRAMES 256
static unsigned str_len(const char *p){unsigned n=0;while(p[n])n++;return n;}
extern void ota_wire_send(const uint8_t *,unsigned);
#define bti_bt_irq tx_bti_bt_irq
#define bti_slot_irq tx_bti_slot_irq
#define plat_bta_job tx_bta_job
#define plat_bta_job_inline tx_bta_job_inline
#define plat_bta_job_keep tx_bta_job_keep
#define plat_bta_job_pending tx_bta_job_pending
#include "tx_aliases.h"
#include "uECC.h"
#include "bt_own_audio.c"
#include "mdma_bluetooth_source.h"
