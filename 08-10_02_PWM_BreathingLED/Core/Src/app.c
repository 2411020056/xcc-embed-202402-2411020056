#include "app.h"
#include "main.h"
#include "tim.h"

volatile uint32_t app_ms;
volatile uint32_t exti_candidates;
static volatile uint8_t key_event;
LedModel led;

void App_Init(void)
{
    app_ms = 0u;
    key_event = 0u;
    exti_candidates = 0u;
    Led_Init(&led, app_ms, BREATH_INTERVAL_MS);
    /* CCR preload is enabled explicitly as well as by HAL PWM configuration. */
    __HAL_TIM_ENABLE_OCxPRELOAD(&htim10, TIM_CHANNEL_1);
#if LAB_FIXED_CCR >= 0
    led.ccr = LAB_FIXED_CCR;
#endif
    __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, led.ccr);
    /* Load PSC/ARR/CCR before enabling output; start in the selected state. */
    htim10.Instance->EGR = TIM_EGR_UG;
    __HAL_TIM_CLEAR_FLAG(&htim10, TIM_FLAG_UPDATE);
    if (HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
    __HAL_TIM_SET_COUNTER(&htim6, 0u);
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
    if (HAL_TIM_Base_Start_IT(&htim6) != HAL_OK) Error_Handler();
}

void App_Process(void)
{
    uint8_t event;
    uint32_t now, saved;
    saved = __get_PRIMASK();
    __disable_irq();
    event = key_event;
    key_event = 0u;
    now = app_ms;
    __set_PRIMASK(saved);
#if defined(LAB_AUTO_DEMO)
    /* Demonstration only: no physical K1 claim. Repeats every 36 seconds. */
    static uint32_t previous = 0xffffffffu;
    uint32_t stage;
    uint32_t t = now % 36000u;
    (void)event;
    stage = t < 8000u ? t / 2000u : (t < 14000u ? 4u : (t < 22000u ? 5u : 6u));
    if (stage != previous) {
        Led_Init(&led, now, stage == 6u ? 10u : 5u);
        if (stage == 4u) led.mode = 1u;
        if (stage >= 5u) { led.mode = 2u; led.ccr = 0u; }
        previous = stage;
    }
    if (stage < 4u) {
        static const uint16_t levels[4] = {0u,200u,400u,800u};
        led.ccr = levels[stage];
    } else Led_Service(&led, now, 0u, 0u);
    __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, led.ccr);
#elif LAB_FIXED_CCR < 0
    Led_Service(&led, now,
                HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_RESET, event);
    __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, led.ccr);
#else
    (void)event;
    (void)now;
    /* Fixed-duty test never calls the effect model, so CCR cannot be overwritten. */
#endif
}

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin == GPIO_PIN_0) {
        key_event = 1u;
        exti_candidates++;
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) app_ms++;
}
