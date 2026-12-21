/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
uint32_t hub_random(void);
#define LWIP_RAND() hub_random()
#define LWIP_PLATFORM_DIAG(x) ((void)0)
#define LWIP_PLATFORM_ASSERT(x) ((void)0)
#define LWIP_NO_INTTYPES_H 1
#define LWIP_NO_CTYPE_H 1
#define LWIP_DECLARE_MEMORY_ALIGNED(name,size) \
    unsigned char name[size] __attribute__((aligned(MEM_ALIGNMENT),section(".pool")))
