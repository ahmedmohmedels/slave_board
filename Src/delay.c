#include "delay.h"

#define SYSTICK_CTRL_ENABLE     (1U << 0)
#define SYSTICK_CTRL_TICKINT    (1U << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1U << 2)   /* AHB (72MHz) */
#define SYSTICK_CTRL_COUNTFLAG  (1U << 16)

void Delay_Init(void) { /* nothing needed for SW delay */ }

void Delay_ms(uint32_t ms) {
    while (ms--) {
        volatile uint32_t i = 8000;
        while (i--);
    }
}

void Delay_us(uint32_t us) {
    while (us--) {
        volatile uint32_t i = 8;
        while (i--);
    }
}
