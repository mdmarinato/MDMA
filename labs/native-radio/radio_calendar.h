/* SPDX-License-Identifier: GPL-3.0-only
 * Integer UTC Gregorian conversion for explicit trusted-clock handoff.
 * No timezone guess, local time, network clock or automatic authority. */
#ifndef MDMA_RADIO_CALENDAR_H
#define MDMA_RADIO_CALENDAR_H
#include <stdint.h>
static inline unsigned rt_leap(unsigned year)
{return year%4u==0&&(year%100u!=0||year%400u==0);}
static inline int rt_calendar_utc(unsigned year,unsigned month,unsigned date,
        unsigned hour,unsigned minute,unsigned second,uint32_t *days,uint32_t *seconds)
{
    static const uint16_t before[]={0,31,59,90,120,151,181,212,243,273,304,334,365};
    if(!days||!seconds||year<1970||year>9999||month<1||month>12||
       hour>=24||minute>=60||second>=60)return 0;
    unsigned leap=rt_leap(year),length=before[month]-before[month-1]+(month==2?leap:0);
    if(!date||date>length)return 0;
    /* BearSSL day zero is 0000-01-01 (year zero includes leap day). */
    unsigned y=year-1;
    uint32_t d=year*365u+y/4u-y/100u+y/400u+1u+before[month-1]+
        (month>2?leap:0)+date-1u;
    *days=d;*seconds=hour*3600u+minute*60u+second;
    return 1;
}
#endif
