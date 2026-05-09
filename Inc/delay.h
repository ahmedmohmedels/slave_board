#ifndef DELAY_H
#define DELAY_H

#include "stm32f103xx.h"

void Delay_Init(void);          /* Init SysTick at 72MHz */
void Delay_ms(uint32_t ms);
void Delay_us(uint32_t us);

#endif /* DELAY_H */
