#include "delay.h"

#define SYSTICK_CTRL_ENABLE     (1U << 0)
#define SYSTICK_CTRL_TICKINT    (1U << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1U << 2)   /* AHB (72MHz) */
#define SYSTICK_CTRL_COUNTFLAG  (1U << 16)

static volatile uint32_t s_tick = 0;

/* 1ms ISR */
void SysTick_Handler(void) {
    s_tick++;
}

void Delay_Init(void) {
    SYSTICK->LOAD = 72000U - 1U;   /* 72MHz / 72000 = 1000Hz = 1ms */
    SYSTICK->VAL  = 0U;
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_TICKINT | SYSTICK_CTRL_ENABLE;
}

void Delay_ms(uint32_t ms) {
    uint32_t start = s_tick;
    while ((s_tick - start) < ms);
}

void Delay_us(uint32_t us) {
    /* One-shot polling for short sub-ms delays */
    SYSTICK->CTRL = 0U;
    while (us--) {
        SYSTICK->LOAD = 72U - 1U;
        SYSTICK->VAL  = 0U;
        SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_ENABLE;
        while (!(SYSTICK->CTRL & SYSTICK_CTRL_COUNTFLAG));
        SYSTICK->CTRL = 0U;
    }
    /* Restore 1ms tick */
    SYSTICK->LOAD = 72000U - 1U;
    SYSTICK->VAL  = 0U;
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_TICKINT | SYSTICK_CTRL_ENABLE;
}

uint32_t Delay_GetTick(void) {
    return s_tick;
}
