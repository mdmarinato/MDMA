// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
#if MDMA_BT_TX
int mdma_source_enable(int on);
int mdma_source_busy(void);
int mdma_source_found(unsigned index,char name[17]);
const char *mdma_source_status(void);
int mdma_source_choose(unsigned index);
void mdma_source_poll(void);
void mdma_source_capture(const int32_t *mix,uint32_t n);
#else
static inline int mdma_source_enable(int on){return on?-1:0;}
static inline int mdma_source_busy(void){return 0;}
static inline int mdma_source_found(unsigned i,char name[17]){(void)i;(void)name;return 0;}
static inline const char *mdma_source_status(void){return "OFF";}
static inline int mdma_source_choose(unsigned i){(void)i;return -1;}
static inline void mdma_source_poll(void){}
static inline void mdma_source_capture(const int32_t *mix,uint32_t n){(void)mix;(void)n;}
#endif
