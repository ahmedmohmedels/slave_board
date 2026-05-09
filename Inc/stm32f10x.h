#ifndef STM32F10X_H
#define STM32F10X_H

#include "stm32f103xx.h"

/* Required by system_stm32f10x.c */
#define STM32F10X_MD

#ifndef __I
#define __I     volatile const
#endif
#ifndef __O
#define __O     volatile
#endif
#ifndef __IO
#define __IO    volatile
#endif

#define HSE_VALUE       8000000UL
#define HSI_VALUE       8000000UL

#define FLASH_BASE      0x08000000UL
#define SRAM_BASE       0x20000000UL

/* SCB */
#define SCB_BASE        (0xE000E000UL + 0x0D00UL)
typedef struct {
    volatile uint32_t CPUID;
    volatile uint32_t ICSR;
    volatile uint32_t VTOR;
    volatile uint32_t AIRCR;
    volatile uint32_t SCR;
    volatile uint32_t CCR;
    volatile uint32_t SHPR[3];
    volatile uint32_t SHCSR;
    volatile uint32_t CFSR;
    volatile uint32_t HFSR;
    volatile uint32_t DFSR;
    volatile uint32_t MMFAR;
    volatile uint32_t BFAR;
    volatile uint32_t AFSR;
} SCB_TypeDef;
#define SCB             ((SCB_TypeDef *)SCB_BASE)

/* RCC extra bits needed by system_stm32f10x.c */
#define RCC_CFGR_SWS            0x0CU
#define RCC_CFGR_SWS_HSI        0x00U
#define RCC_CFGR_SWS_HSE        0x04U
#define RCC_CFGR_SWS_PLL_VAL    0x08U
#define RCC_CFGR_PLLMULL        (0xFU << 18)
#define RCC_CFGR_PLLSRC         (1U << 16)
#define RCC_CFGR_PLLXTPRE       (1U << 17)
#define RCC_CFGR_HPRE           (0xFU << 4)

/* SYSCLK frequency options — select 72MHz via PLL */
#define SYSCLK_FREQ_72MHz       72000000

#endif /* STM32F10X_H */
