#ifndef DHT11_H
#define DHT11_H
#include "main.h"
typedef struct {
 uint32_t successes, failures, completed_ms;
 int16_t temperature10;
 uint16_t humidity10;
 uint8_t raw[5],valid,status;
} DHT11_Data;
extern volatile DHT11_Data dht11;
void DHT11_Init(void);
void DHT11_Task(void);
void DHT11_EdgeIRQ(void);
#endif
