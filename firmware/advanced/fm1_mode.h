/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "fm1_cc.h"

FM1_INLINE void fm1_mode_sync(void)
{
    __asm__ volatile("csync" ::: "memory");
}
