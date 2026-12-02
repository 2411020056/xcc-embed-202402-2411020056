#ifndef CLOCK_MODEL_H
#define CLOCK_MODEL_H
#include <stdint.h>
typedef struct { uint8_t year,month,day,week,hour,minute,second; } Clock;
int Clock_Valid(const uint8_t p[7]);
void Clock_Tick(volatile Clock *c);
int DHT_Decode(const uint8_t raw[5], int16_t *temperature10, uint16_t *humidity10);
#endif
