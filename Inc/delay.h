#ifndef DELAY_H
#define DELAY_H

#include "stm32f103xx.h"

void     Delay_Init(void);          /* Init SysTick at 72MHz */
void     Delay_ms(uint32_t ms);
void     Delay_us(uint32_t us);
uint32_t Delay_GetTick(void);       /* ms tick counter (incremented by SysTick ISR) */

#endif /* DELAY_H */
