// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
#ifdef MDMA_RADIO
int mdma_ble_enable(int on);
int mdma_ble_enabled(void);
uint32_t mdma_ble_overflows(void);
int mdma_ble_connected(void);
int mdma_ble_get(uint8_t *st,uint8_t *d1,uint8_t *d2);
#else
static inline int mdma_ble_enable(int on){return on?-1:0;}
static inline int mdma_ble_enabled(void){return 0;}
static inline uint32_t mdma_ble_overflows(void){return 0;}
static inline int mdma_ble_connected(void){return 0;}
static inline int mdma_ble_get(uint8_t *st,uint8_t *d1,uint8_t *d2)
{(void)st;(void)d1;(void)d2;return 0;}
#endif
