#include "clock_model.h"
int Clock_Valid(const uint8_t p[7])
{
    static const uint8_t days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    unsigned y=2000u+p[0], last;
    if(p[0]>99 || p[1]<1 || p[1]>12 || p[3]<1 || p[3]>7 ||
       p[4]>23 || p[5]>59 || p[6]>59) return 0;
    last=days[p[1]-1];
    if(p[1]==2 && ((y%4==0 && y%100!=0) || y%400==0)) ++last;
    return p[2]>=1 && p[2]<=last;
}
void Clock_Tick(volatile Clock *c)
{
    if(++c->second>=60){c->second=0;
        if(++c->minute>=60){c->minute=0;
            if(++c->hour>=24)c->hour=0;
        }
    }
    /* Basic assignment: date/week do not advance at midnight. */
}
int DHT_Decode(const uint8_t r[5], int16_t *t, uint16_t *h)
{
    int16_t value;
    if((uint8_t)(r[0]+r[1]+r[2]+r[3])!=r[4])return 3;
    value=(int16_t)(r[2]*10u+(r[3]&0x7f));
    *t=(r[3]&0x80)?-value:value;
    *h=(uint16_t)(r[0]*10u+r[1]);
    return 0;
}
