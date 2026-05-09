#include "delay.h"

#define SYSTICK_CTRL_ENABLE     (1U << 0)
#define SYSTICK_CTRL_TICKINT    (1U << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1U << 2)   /* AHB (72MHz) */
#define SYSTICK_CTRL_COUNTFLAG  (1U << 16)

void Delay_Init(void) { /* SysTick runs on AHB=72MHz, no init needed */ }

void Delay_ms(uint32_t ms) {
    while (ms--) {
        SYSTICK->LOAD = 72000U - 1U;
        SYSTICK->VAL  = 0U;
        SYSTICK->CTRL = 0x5U;   /* CLKSOURCE=AHB, ENABLE */
        while (!(SYSTICK->CTRL & (1U << 16)));
        SYSTICK->CTRL = 0U;
    }
}

void Delay_us(uint32_t us) {
    while (us--) {
        SYSTICK->LOAD = 72U - 1U;
        SYSTICK->VAL  = 0U;
        SYSTICK->CTRL = 0x5U;
        while (!(SYSTICK->CTRL & (1U << 16)));
        SYSTICK->CTRL = 0U;
    }
}
