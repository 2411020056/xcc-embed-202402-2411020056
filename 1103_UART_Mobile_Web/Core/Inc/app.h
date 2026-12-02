#ifndef APP_H
#define APP_H
#include "main.h"
#include "clock_model.h"
extern UART_HandleTypeDef huart1;
extern volatile Clock clock_now;
extern volatile uint32_t uart_bytes,uart_frames,uart_rejected,uart_errors,uart_overflows;
extern volatile uint32_t key_counts[3],scan_ticks;
void App_Init(void);
void App_Task(void);
void App_KeyIRQ(uint16_t pin);
#endif
