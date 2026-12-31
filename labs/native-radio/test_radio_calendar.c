/* SPDX-License-Identifier: GPL-3.0-only */
#include "radio_trust.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    RadioClock c={0};uint32_t days,seconds;
    assert(rt_clock_anchor_utc(&c,1,7,1970,1,1,0,0,0,0)&&c.days==719528u);
    assert(rt_clock_anchor_utc(&c,1,7,2000,2,29,23,59,59,10));
    assert(rt_clock_get(&c,7,1010,&days,&seconds)&&days==c.days+1&&!seconds);
    assert(!rt_clock_anchor_utc(&c,1,7,2100,2,29,0,0,0,0)&&!c.valid);
    assert(!rt_clock_anchor_utc(&c,0,7,2026,12,31,0,0,0,0)&&!c.valid);
    assert(!rt_clock_anchor_utc(&c,1,7,2026,12,31,23,59,60,0));
    assert(rt_clock_anchor_utc(&c,1,7,9999,12,31,23,59,59,0)&&c.days==3652424u);
    unsigned y,m,d,h,i,s;uint32_t expected_days,expected_seconds;unsigned count=0;
    while(scanf("%u %u %u %u %u %u %u %u",&y,&m,&d,&h,&i,&s,&expected_days,&expected_seconds)==8){
        assert(rt_calendar_utc(y,m,d,h,i,s,&days,&seconds));
        assert(days==expected_days&&seconds==expected_seconds);++count;
    }
    assert(count==50000);
    printf("calendar UTC: %u independent Python Gregorian samples + strict leap/year/second/authority guards\n",count);
}
