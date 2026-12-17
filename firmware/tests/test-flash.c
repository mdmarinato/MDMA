/* SPDX-License-Identifier: GPL-3.0-only */
#include "fm1_flash_map.h"
_Static_assert(FL_JEDEC_OK(0x856014u),"missing Puya P25Q80");
_Static_assert(FL_JEDEC_OK(0xB36014u),"missing UC25HQ80");
_Static_assert(!FL_JEDEC_OK(0u) && !FL_JEDEC_OK(0xFFFFFFu),"unknown flash");
int main(void){return 0;}
