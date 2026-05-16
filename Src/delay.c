#include "delay.h"
#include "stm32f103xx.h"

#define SYSTICK_CTRL_ENABLE     (1U << 0)
#define SYSTICK_CTRL_TICKINT    (1U << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1U << 2)
#define SYSTICK_CTRL_COUNTFLAG  (1U << 16)

static volatile uint32_t s_tick = 0;
volatile uint8_t led_breath_en = 0;

void SysTick_Handler(void) {
    static uint8_t  duty     = 0;
    static uint8_t  rising   = 1;
    static uint8_t  pwm_cnt  = 0;
    static uint16_t step_cnt = 0;

    s_tick++;

    if (!led_breath_en) return;

    /* 10ms PWM period (10 ticks), duty 0-100 */
    pwm_cnt++;
    if (pwm_cnt >= 10U) pwm_cnt = 0;

    /* PC13 active LOW */
    if (pwm_cnt < (duty / 10U))
        GPIOC->BRR  = (1U << 13);   /* ON  */
    else
        GPIOC->BSRR = (1U << 13);   /* OFF */

    /* Step duty every 20ms → full breath = 10*20*2ms = 400ms * 2 = ~4sec */
    step_cnt++;
    if (step_cnt >= 20U) {
        step_cnt = 0;
        if (rising) { if (duty < 100U) duty++; else rising = 0; }
        else        { if (duty > 0U)   duty--; else rising = 1; }
    }
}

void Delay_Init(void) {
    SYSTICK->LOAD = 72000U - 1U;
    SYSTICK->VAL  = 0U;
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_TICKINT | SYSTICK_CTRL_ENABLE;
}

void Delay_ms(uint32_t ms) {
    uint32_t start = s_tick;
    while ((s_tick - start) < ms);
}

void Delay_us(uint32_t us) {
    SYSTICK->CTRL = 0U;
    while (us--) {
        SYSTICK->LOAD = 72U - 1U;
        SYSTICK->VAL  = 0U;
        SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_ENABLE;
        while (!(SYSTICK->CTRL & SYSTICK_CTRL_COUNTFLAG));
        SYSTICK->CTRL = 0U;
    }
    SYSTICK->LOAD = 72000U - 1U;
    SYSTICK->VAL  = 0U;
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_TICKINT | SYSTICK_CTRL_ENABLE;
}

uint32_t Delay_GetTick(void) {
    return s_tick;
}
