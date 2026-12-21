// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
#ifdef MDMA_RADIO
unsigned mdma_bt_seconds(void);
int mdma_bt_device(unsigned index,char id[5]);
int mdma_bt_enable(int on);
void mdma_bt_pair(int on);
int mdma_bt_connected(void);
int mdma_bt_pairing(void);
int mdma_bt_busy(void);
int mdma_bt_enabled(void);
const char *mdma_bt_status(void);
void mdma_bt_poll(void);
void mdma_bt_mix(int32_t *out, uint32_t n);
#else
static inline unsigned mdma_bt_seconds(void){return 0;}
static inline int mdma_bt_device(unsigned i,char id[5]){(void)i;(void)id;return 0;}
static inline int mdma_bt_enable(int on){return on?-1:0;}
static inline void mdma_bt_pair(int on){(void)on;}
static inline int mdma_bt_connected(void){return 0;}
static inline int mdma_bt_pairing(void){return 0;}
static inline int mdma_bt_busy(void){return 0;}
static inline int mdma_bt_enabled(void){return 0;}
static inline const char *mdma_bt_status(void){return "NO RADIO";}
static inline void mdma_bt_poll(void){}
static inline void mdma_bt_mix(int32_t *out,uint32_t n){(void)out;(void)n;}
#endif
