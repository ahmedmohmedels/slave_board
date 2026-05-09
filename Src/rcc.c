#include "rcc.h"

void RCC_Init(void) {
    /* 1. Enable HSE with timeout */
    uint32_t timeout = 100000;
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY) && --timeout);

    if (timeout == 0) {
        /* HSE failed — run on HSI 8MHz, no PLL */
        RCC->CR &= ~RCC_CR_HSEON;
        return;
    }

    /* 2. Set Flash latency to 2 wait states (required at 72MHz) */
    FLASH_ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    /* 3. Configure PLL: HSE source, x9 => 8 * 9 = 72MHz */
    RCC->CFGR |= RCC_CFGR_PLLSRC;      /* HSE as PLL source */
    RCC->CFGR |= RCC_CFGR_PLLMULL9;    /* PLL x9 */

    /* 4. APB1 prescaler = /2 => 36MHz max */
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;

    /* 5. Enable PLL */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    /* 6. Switch SYSCLK to PLL */
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & 0x0CU) != RCC_CFGR_SWS_PLL);
}
