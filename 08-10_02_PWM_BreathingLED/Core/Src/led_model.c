#include "led_model.h"
#include <string.h>

static void next_mode(LedModel *s, uint32_t now)
{
    s->mode = (uint8_t)((s->mode + 1u) % 3u);
    s->switches++;
    s->effect_ms = now;
    s->phase = 0u;
    s->rising = 1u;
    s->ccr = s->mode == 2u ? 0u : LED_TOP;
}

void Led_Init(LedModel *s, uint32_t now, uint16_t interval_ms)
{
    memset(s, 0, sizeof(*s));
    s->sample_ms = s->effect_ms = now;
    s->interval_ms = interval_ms ? interval_ms : 5u;
    s->ccr = LED_TOP;
    s->rising = 1u;
}

void Led_Service(LedModel *s, uint32_t now, uint8_t low, uint8_t candidate)
{
    uint32_t elapsed, steps;
    /* 0: idle, 1: confirming candidate, 2: pressed / waiting for release. */
    if (candidate && s->key_state != 2u) s->pending = 1u;
    elapsed = now - s->sample_ms; /* Unsigned subtraction tolerates tick wrap. */
    if (!elapsed) return;
    s->sample_ms = now;
    if (elapsed != 1u) {
        /* Do not invent past GPIO samples after a breakpoint or a stall. */
        s->low_samples = s->high_samples = 0u;
        s->missed_samples += elapsed - 1u;
    }
    if (s->key_state == 0u && s->pending) {
        s->key_state = 1u;
        s->low_samples = s->high_samples = 0u;
    }
    s->pending = 0u;
    if (s->key_state == 1u) {
        if (low) {
            s->high_samples = 0u;
            if (++s->low_samples >= KEY_DEBOUNCE_MS) {
                s->presses++;
                next_mode(s, now);
                s->key_state = 2u;
                s->low_samples = s->high_samples = 0u;
            }
        } else {
            s->low_samples = 0u;
            if (++s->high_samples >= KEY_DEBOUNCE_MS) {
                s->key_state = 0u;
                s->high_samples = 0u;
            }
        }
    } else if (s->key_state == 2u) {
        if (low) s->high_samples = 0u;
        else if (++s->high_samples >= KEY_DEBOUNCE_MS) {
            s->releases++;
            s->key_state = 0u;
            s->high_samples = 0u;
        }
    }
    if (s->mode == 0u) s->ccr = LED_TOP;
    else if (s->mode == 1u) {
        steps = (now - s->effect_ms) / 500u;
        if (steps) {
            s->effect_ms += steps * 500u;
            if (steps & 1u) s->ccr = (uint16_t)(LED_TOP - s->ccr);
        }
    } else {
        steps = (now - s->effect_ms) / s->interval_ms;
        if (steps) {
            s->effect_ms += steps * s->interval_ms;
            s->phase = (uint16_t)((s->phase + steps % 400u) % 400u);
            s->rising = s->phase < 200u;
            s->ccr = (uint16_t)((s->phase <= 200u ? s->phase : 400u - s->phase) * LED_STEP);
        }
    }
}
