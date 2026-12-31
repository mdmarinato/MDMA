/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#define MDMA_PACKED_LEAD_LAB 1
#define MDMA_PACKED_LEAD_REFERENCE 1
typedef struct {int32_t b0,a1,a2;} LeadCoefficients;
#include "mdma_lead_tables.h"
static int32_t interp(int32_t a,int32_t b,unsigned f){return a+(int32_t)(((int64_t)(b-a)*f)>>8);}
int main(void)
{
    unsigned comparisons=0;
    for(unsigned p=0;p<3;p++)for(unsigned bin=0;bin<241;bin++){
        LeadCoefficients a=lead_lowpass_unpack(p,bin),b=lead_lowpass_unpack(p,bin<240?bin+1:bin);
        LeadCoefficients x=lead_lowpass[p][bin],y=lead_lowpass[p][bin<240?bin+1:bin];
        assert(a.b0==x.b0&&a.a1==x.a1&&a.a2==x.a2);
        for(unsigned f=0;f<256;f++){
            assert(interp(a.b0,b.b0,f)==interp(x.b0,y.b0,f));
            assert(interp(a.a1,b.a1,f)==interp(x.a1,y.a1,f));
            assert(interp(a.a2,b.a2,f)==interp(x.a2,y.a2,f));comparisons+=3;
        }
    }
    assert(sizeof lead_lowpass==8676&&sizeof lead_lowpass_packed+sizeof lead_lowpass_correction==5877);
    printf("All 2169 lead filter coefficients and %u fractional interpolants bit-exact; 8676 -> 5877 B data\n",comparisons);
}
