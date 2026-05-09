#include "delay.h"

#define SYSTICK_CTRL_ENABLE     (1U << 0)
#define SYSTICK_CTRL_TICKINT    (1U << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1U << 2)   /* AHB (72MHz) */
#define SYSTICK_CTRL_COUNTFLAG  (1U << 16)

void Delay_Init(void) {
    /* Use AHB clock (72MHz) without interrupt */
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE;
}

void Delay_ms(uint32_t ms) {
    while (ms--) {
        SYSTICK->LOAD = 8000U - 1U;    /* 1ms at 8MHz (HSI fallback safe) */
        SYSTICK->VAL  = 0U;
        SYSTICK->CTRL |= SYSTICK_CTRL_ENABLE;
        while (!(SYSTICK->CTRL & SYSTICK_CTRL_COUNTFLAG));
        SYSTICK->CTRL &= ~SYSTICK_CTRL_ENABLE;
    }
}

void Delay_us(uint32_t us) {
    while (us--) {
        SYSTICK->LOAD = 8U - 1U;       /* 1us at 8MHz */
        SYSTICK->VAL  = 0U;
        SYSTICK->CTRL |= SYSTICK_CTRL_ENABLE;
        while (!(SYSTICK->CTRL & SYSTICK_CTRL_COUNTFLAG));
        SYSTICK->CTRL &= ~SYSTICK_CTRL_ENABLE;
    }
}
