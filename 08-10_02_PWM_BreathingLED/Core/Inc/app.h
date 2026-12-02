#ifndef APP_H
#define APP_H
#include "led_model.h"
#ifndef BREATH_INTERVAL_MS
#define BREATH_INTERVAL_MS 5u
#endif
/* -1: interactive three modes; 0..800: fixed CCR, effects disabled. */
#ifndef LAB_FIXED_CCR
#define LAB_FIXED_CCR (-1)
#endif
extern volatile uint32_t app_ms;
extern volatile uint32_t exti_candidates;
extern LedModel led;
void App_Init(void);
void App_Process(void);
#endif
