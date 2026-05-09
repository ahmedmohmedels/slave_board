#ifndef TIMER_H
#define TIMER_H

#include "stm32f103xx.h"

void TIM2_Init_Basic(uint32_t prescaler, uint32_t period);
void TIM2_Start(void);
void TIM2_Stop(void);
uint32_t TIM2_GetCount(void);

void TIM3_Init_PWM(uint32_t prescaler, uint32_t period);
void TIM3_SetDutyCycle(uint8_t channel, uint32_t duty);

#endif /* TIMER_H */
