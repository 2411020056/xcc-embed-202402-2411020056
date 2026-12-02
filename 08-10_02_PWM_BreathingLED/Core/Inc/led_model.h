#ifndef LED_MODEL_H
#define LED_MODEL_H
#include <stdint.h>
#define LED_TOP 800u
#define LED_STEP 4u
#define KEY_DEBOUNCE_MS 20u
typedef struct {
    uint32_t sample_ms, effect_ms, switches, presses, releases, missed_samples;
    uint16_t ccr, phase, low_samples, high_samples, interval_ms;
    uint8_t mode, key_state, pending, rising;
} LedModel;
void Led_Init(LedModel *s, uint32_t now, uint16_t interval_ms);
void Led_Service(LedModel *s, uint32_t now, uint8_t low, uint8_t candidate);
#endif
