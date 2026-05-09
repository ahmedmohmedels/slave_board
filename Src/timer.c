#include "timer.h"

#define TIM_CR1_CEN     (1U << 0)
#define TIM_CR1_ARPE    (1U << 7)
#define TIM_CCMR1_OC1M_PWM1 (0x6U << 4)
#define TIM_CCMR1_OC2M_PWM1 (0x6U << 12)
#define TIM_CCMR2_OC3M_PWM1 (0x6U << 4)
#define TIM_CCMR2_OC4M_PWM1 (0x6U << 12)
#define TIM_CCER_CC1E   (1U << 0)
#define TIM_CCER_CC2E   (1U << 4)
#define TIM_CCER_CC3E   (1U << 8)
#define TIM_CCER_CC4E   (1U << 12)

/* ---- TIM2 Basic (APB1, 36MHz x2 = 72MHz timer clock) ---- */
void TIM2_Init_Basic(uint32_t prescaler, uint32_t period) {
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->PSC = prescaler - 1;
    TIM2->ARR = period - 1;
    TIM2->CR1 |= TIM_CR1_ARPE;
    TIM2->EGR = 1U;  /* UG - reload PSC/ARR */
}

void TIM2_Start(void) { TIM2->CR1 |= TIM_CR1_CEN; }
void TIM2_Stop(void)  { TIM2->CR1 &= ~TIM_CR1_CEN; }
uint32_t TIM2_GetCount(void) { return TIM2->CNT; }

/* ---- TIM3 PWM on CH1..4 (PB: CH1=PA6, CH2=PA7, CH3=PB0, CH4=PB1) ---- */
void TIM3_Init_PWM(uint32_t prescaler, uint32_t period) {
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    TIM3->PSC  = prescaler - 1;
    TIM3->ARR  = period - 1;
    TIM3->CR1 |= TIM_CR1_ARPE;

    /* PWM mode 1 on all channels */
    TIM3->CCMR1 = TIM_CCMR1_OC1M_PWM1 | (1U << 3) |    /* OC1PE */
                  TIM_CCMR1_OC2M_PWM1 | (1U << 11);     /* OC2PE */
    TIM3->CCMR2 = TIM_CCMR2_OC3M_PWM1 | (1U << 3) |
                  TIM_CCMR2_OC4M_PWM1 | (1U << 11);

    TIM3->CCER  = TIM_CCER_CC1E | TIM_CCER_CC2E |
                  TIM_CCER_CC3E | TIM_CCER_CC4E;

    TIM3->EGR = 1U;
    TIM3->CR1 |= TIM_CR1_CEN;
}

void TIM3_SetDutyCycle(uint8_t channel, uint32_t duty) {
    switch (channel) {
        case 1: TIM3->CCR1 = duty; break;
        case 2: TIM3->CCR2 = duty; break;
        case 3: TIM3->CCR3 = duty; break;
        case 4: TIM3->CCR4 = duty; break;
    }
}
