#ifndef STM32F103XX_H
#define STM32F103XX_H

#include <stdint.h>

/* Base Addresses */
#define PERIPH_BASE         0x40000000UL
#define APB1PERIPH_BASE     PERIPH_BASE
#define APB2PERIPH_BASE     (PERIPH_BASE + 0x00010000UL)
#define AHBPERIPH_BASE      (PERIPH_BASE + 0x00020000UL)

/* RCC */
#define RCC_BASE            (AHBPERIPH_BASE + 0x1000UL)

/* GPIO */
#define GPIOA_BASE          (APB2PERIPH_BASE + 0x0800UL)
#define GPIOB_BASE          (APB2PERIPH_BASE + 0x0C00UL)
#define GPIOC_BASE          (APB2PERIPH_BASE + 0x1000UL)

/* USART */
#define USART1_BASE         (APB2PERIPH_BASE + 0x3800UL)
#define USART2_BASE         (APB1PERIPH_BASE + 0x4400UL)

/* Timers */
#define TIM1_BASE           (APB2PERIPH_BASE + 0x2C00UL)
#define TIM2_BASE           (APB1PERIPH_BASE + 0x0000UL)
#define TIM3_BASE           (APB1PERIPH_BASE + 0x0400UL)

/* SysTick */
#define SCS_BASE            0xE000E000UL
#define SYSTICK_BASE        (SCS_BASE + 0x0010UL)

/* =========== Register Structs =========== */

typedef struct {
    volatile uint32_t CR;
    volatile uint32_t CFGR;
    volatile uint32_t CIR;
    volatile uint32_t APB2RSTR;
    volatile uint32_t APB1RSTR;
    volatile uint32_t AHBENR;
    volatile uint32_t APB2ENR;
    volatile uint32_t APB1ENR;
    volatile uint32_t BDCR;
    volatile uint32_t CSR;
} RCC_TypeDef;

typedef struct {
    volatile uint32_t CRL;
    volatile uint32_t CRH;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t BRR;
    volatile uint32_t LCKR;
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} USART_TypeDef;

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMCR;
    volatile uint32_t DIER;
    volatile uint32_t SR;
    volatile uint32_t EGR;
    volatile uint32_t CCMR1;
    volatile uint32_t CCMR2;
    volatile uint32_t CCER;
    volatile uint32_t CNT;
    volatile uint32_t PSC;
    volatile uint32_t ARR;
    volatile uint32_t RCR;
    volatile uint32_t CCR1;
    volatile uint32_t CCR2;
    volatile uint32_t CCR3;
    volatile uint32_t CCR4;
    volatile uint32_t BDTR;
    volatile uint32_t DCR;
    volatile uint32_t DMAR;
} TIM_TypeDef;

typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
} SysTick_TypeDef;

/* =========== Peripheral Pointers =========== */
#define RCC         ((RCC_TypeDef *)RCC_BASE)
#define GPIOA       ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB       ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC       ((GPIO_TypeDef *)GPIOC_BASE)
#define USART1      ((USART_TypeDef *)USART1_BASE)
#define USART2      ((USART_TypeDef *)USART2_BASE)
#define TIM1        ((TIM_TypeDef *)TIM1_BASE)
#define TIM2        ((TIM_TypeDef *)TIM2_BASE)
#define TIM3        ((TIM_TypeDef *)TIM3_BASE)
#define SYSTICK     ((SysTick_TypeDef *)SYSTICK_BASE)

/* =========== RCC Bit Definitions =========== */
#define RCC_CR_HSEON        (1U << 16)
#define RCC_CR_HSERDY       (1U << 17)
#define RCC_CR_PLLON        (1U << 24)
#define RCC_CR_PLLRDY       (1U << 25)

#define RCC_CFGR_SW_PLL     (0x02U)
#define RCC_CFGR_SWS_PLL    (0x08U)
#define RCC_CFGR_PLLSRC     (1U << 16)
#define RCC_CFGR_PLLMULL9   (0x7U << 18)   /* x9 */
#define RCC_CFGR_PPRE1_DIV2 (0x4U << 8)    /* APB1 /2 */

#define RCC_APB2ENR_IOPAEN  (1U << 2)
#define RCC_APB2ENR_IOPBEN  (1U << 3)
#define RCC_APB2ENR_IOPCEN  (1U << 4)
#define RCC_APB2ENR_USART1EN (1U << 14)
#define RCC_APB2ENR_TIM1EN  (1U << 11)
#define RCC_APB2ENR_AFIOEN  (1U << 0)

#define RCC_APB1ENR_USART2EN (1U << 17)
#define RCC_APB1ENR_TIM2EN  (1U << 0)
#define RCC_APB1ENR_TIM3EN  (1U << 1)
#define RCC_APB1ENR_I2C1EN  (1U << 21)
#define RCC_APB2ENR_IOPBEN_ALT (1U << 3)  /* already defined, alias */

/* I2C */
#define I2C1_BASE           (APB1PERIPH_BASE + 0x5400UL)

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
} I2C_TypeDef;

#define I2C1  ((I2C_TypeDef *)I2C1_BASE)

/* I2C CR1 bits */
#define I2C_CR1_PE          (1U << 0)
#define I2C_CR1_START       (1U << 8)
#define I2C_CR1_STOP        (1U << 9)
#define I2C_CR1_ACK         (1U << 10)
#define I2C_CR1_SWRST       (1U << 15)

/* I2C SR1 bits */
#define I2C_SR1_SB          (1U << 0)
#define I2C_SR1_ADDR        (1U << 1)
#define I2C_SR1_BTF         (1U << 2)
#define I2C_SR1_TXE         (1U << 7)
#define I2C_SR1_RXNE        (1U << 6)
#define I2C_SR1_AF          (1U << 10)

/* EXTI */
#define EXTI_BASE           0x40010400UL
typedef struct {
    volatile uint32_t IMR;
    volatile uint32_t EMR;
    volatile uint32_t RTSR;
    volatile uint32_t FTSR;
    volatile uint32_t SWIER;
    volatile uint32_t PR;
} EXTI_TypeDef;
#define EXTI  ((EXTI_TypeDef *)EXTI_BASE)

/* AFIO */
#define AFIO_BASE           0x40010000UL
typedef struct {
    volatile uint32_t EVCR;
    volatile uint32_t MAPR;
    volatile uint32_t EXTICR[4];
} AFIO_TypeDef;
#define AFIO  ((AFIO_TypeDef *)AFIO_BASE)

/* NVIC */
#define NVIC_BASE           0xE000E100UL
typedef struct {
    volatile uint32_t ISER[8];
    uint32_t RESERVED[24];
    volatile uint32_t ICER[8];
} NVIC_TypeDef;
#define NVIC  ((NVIC_TypeDef *)NVIC_BASE)
#define NVIC_EnableIRQ(irq)  (NVIC->ISER[(irq) >> 5] = (1U << ((irq) & 0x1F)))

/* EXTI IRQ numbers */
#define EXTI1_IRQn  7U
#define FLASH_BASE          0x40022000UL
#define FLASH_ACR           (*(volatile uint32_t *)(FLASH_BASE + 0x00))
#define FLASH_ACR_LATENCY_2 (0x02U)
#define FLASH_ACR_PRFTBE    (1U << 4)

#endif /* STM32F103XX_H */
