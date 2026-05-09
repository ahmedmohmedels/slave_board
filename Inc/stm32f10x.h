#ifndef STM32F10X_H
#define STM32F10X_H

#include "stm32f103xx.h"

#ifndef __I
#define __I     volatile const
#endif
#ifndef __O
#define __O     volatile
#endif
#ifndef __IO
#define __IO    volatile
#endif

/* Device family */
#ifndef STM32F10X_MD
#define STM32F10X_MD
#endif

/* HSE/HSI */
#define HSE_VALUE               8000000UL
#define HSI_VALUE               8000000UL
#define HSE_STARTUP_TIMEOUT     0x0500U

/* RESET/SET enum */
typedef enum { RESET = 0, SET = !RESET } FlagStatus;

/* Memory */
#undef  FLASH_BASE
#define FLASH_BASE              0x08000000UL
#define SRAM_BASE               0x20000000UL

/* SCB */
#define SCB_BASE                (0xE000E000UL + 0x0D00UL)
typedef struct {
    __I  uint32_t CPUID;
    __IO uint32_t ICSR;
    __IO uint32_t VTOR;
    __IO uint32_t AIRCR;
    __IO uint32_t SCR;
    __IO uint32_t CCR;
    __IO uint8_t  SHP[12];
    __IO uint32_t SHCSR;
    __IO uint32_t CFSR;
    __IO uint32_t HFSR;
    __IO uint32_t DFSR;
    __IO uint32_t MMFAR;
    __IO uint32_t BFAR;
    __IO uint32_t AFSR;
} SCB_TypeDef;
#define SCB                     ((SCB_TypeDef *)SCB_BASE)

/* FLASH registers */
typedef struct {
    __IO uint32_t ACR;
    __IO uint32_t KEYR;
    __IO uint32_t OPTKEYR;
    __IO uint32_t SR;
    __IO uint32_t CR;
    __IO uint32_t AR;
    __IO uint32_t RESERVED;
    __IO uint32_t OBR;
    __IO uint32_t WRPR;
} FLASH_TypeDef;
#define FLASH_R_BASE            0x40022000UL
#define FLASH                   ((FLASH_TypeDef *)FLASH_R_BASE)
#define FLASH_ACR_PRFTBE        (1U << 4)
#define FLASH_ACR_LATENCY       (0x7U)
#define FLASH_ACR_LATENCY_0     (0x0U)
#define FLASH_ACR_LATENCY_1     (0x1U)
#define FLASH_ACR_LATENCY_2     (0x2U)

/* RCC bit definitions */
#define RCC_CFGR_SWS            0x0CU
#define RCC_CFGR_SW             (0x3U)
#define RCC_CFGR_SW_HSE         (0x1U)
#define RCC_CFGR_SW_PLL         (0x2U)
#define RCC_CFGR_HPRE_DIV1      (0x0U << 4)
#define RCC_CFGR_PPRE1_DIV1     (0x0U << 8)
#define RCC_CFGR_PPRE1_DIV2     (0x4U << 8)
#define RCC_CFGR_PPRE2_DIV1     (0x0U << 11)
#define RCC_CFGR_PLLSRC_HSE     (1U << 16)
#define RCC_CFGR_PLLXTPRE       (1U << 17)
#define RCC_CFGR_PLLXTPRE_HSE_Div2  (1U << 17)
#define RCC_CFGR_PLLXTPRE_PREDIV1_Div2 (1U << 17)
#define RCC_CFGR_PLLSRC_PREDIV1 (1U << 16)
#define RCC_CFGR_PLLMULL        (0xFU << 18)
#define RCC_CFGR_PLLMULL6       (0x4U << 18)
#define RCC_CFGR_PLLMULL7       (0x5U << 18)
#define RCC_CFGR_PLLMULL9       (0x7U << 18)

#endif /* STM32F10X_H */
