/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#define MDMA_PACKED_MIX_LAB 1
#define MDMA_PACKED_MIX_REFERENCE 1
#include "mdma_mix_tables.h"
int main(void)
{
    const int32_t *const original[]={mix_comp0,mix_comp1,mix_comp2};
    const uint16_t *const packed[]={mix_comp0_packed,mix_comp1_packed,mix_comp2_packed};
    const unsigned high[]={MIX_COMP0_HIGH,MIX_COMP1_HIGH,MIX_COMP2_HIGH};
    unsigned tests=0;
    for(unsigned k=0;k<3;k++){
        for(unsigned i=0;i<=1024;i++){
            int32_t a=packed[k][i]+(i<high[k]?65536:0);
            assert(a==original[k][i]);
            if(i==1024)break;
            int32_t b=packed[k][i+1]+(i+1<high[k]?65536:0);
            for(unsigned f=0;f<128;f++){
                assert(a+((b-a)*(int32_t)f>>7)==original[k][i]+((original[k][i+1]-original[k][i])*(int32_t)f>>7));++tests;
            }
        }
    }
    printf("all 3075 compressor entries and %u interpolants exact; 12300 -> 6150 B data\n",tests);
}
