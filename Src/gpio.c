#include "gpio.h"

void GPIO_PinMode(GPIO_TypeDef *GPIOx, uint8_t pin, uint8_t mode) {
    if (pin < 8) {
        GPIOx->CRL &= ~(0xFU << (pin * 4));
        GPIOx->CRL |=  ((uint32_t)mode << (pin * 4));
    } else {
        pin -= 8;
        GPIOx->CRH &= ~(0xFU << (pin * 4));
        GPIOx->CRH |=  ((uint32_t)mode << (pin * 4));
    }
}

void GPIO_WritePin(GPIO_TypeDef *GPIOx, uint8_t pin, uint8_t state) {
    if (state)
        GPIOx->BSRR = (1U << pin);
    else
        GPIOx->BRR  = (1U << pin);
}

void GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint8_t pin) {
    GPIOx->ODR ^= (1U << pin);
}

uint8_t GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint8_t pin) {
    return (GPIOx->IDR >> pin) & 0x01U;
}
