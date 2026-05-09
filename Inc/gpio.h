#ifndef GPIO_H
#define GPIO_H

#include "stm32f103xx.h"

/* Pin modes (CNF:MODE combined for CRL/CRH nibble) */
#define GPIO_MODE_INPUT_ANALOG      0x0U
#define GPIO_MODE_INPUT_FLOAT       0x4U
#define GPIO_MODE_INPUT_PUPD        0x8U
#define GPIO_MODE_OUTPUT_PP_2MHZ    0x2U
#define GPIO_MODE_OUTPUT_PP_10MHZ   0x1U
#define GPIO_MODE_OUTPUT_PP_50MHZ   0x3U
#define GPIO_MODE_OUTPUT_OD_50MHZ   0x7U
#define GPIO_MODE_AF_PP_50MHZ       0xBU
#define GPIO_MODE_AF_OD_50MHZ       0xFU

void GPIO_PinMode(GPIO_TypeDef *GPIOx, uint8_t pin, uint8_t mode);
void GPIO_WritePin(GPIO_TypeDef *GPIOx, uint8_t pin, uint8_t state);
void GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint8_t pin);
uint8_t GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint8_t pin);

#endif /* GPIO_H */
