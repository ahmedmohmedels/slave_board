#include "i2c.h"
#include "gpio.h"

/* Timeout loop count (~100k iterations safe at 72MHz) */
#define I2C_TIMEOUT  100000U

static uint8_t wait_flag(volatile uint32_t *reg, uint32_t flag) {
    uint32_t t = I2C_TIMEOUT;
    while (!(*reg & flag)) { if (--t == 0) return 0; }
    return 1;
}

void I2C1_Init(void) {
    /* Enable clocks */
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;

    /* PB6=SCL, PB7=SDA: AF open-drain */
    GPIO_PinMode(GPIOB, 6, GPIO_MODE_AF_OD_50MHZ);
    GPIO_PinMode(GPIOB, 7, GPIO_MODE_AF_OD_50MHZ);

    /* Reset I2C */
    I2C1->CR1 = I2C_CR1_SWRST;
    I2C1->CR1 = 0;

    /* APB1 = 36MHz */
    I2C1->CR2  = 36U;
    /* 100kHz standard mode: CCR = 36MHz / (2 * 100kHz) = 180 */
    I2C1->CCR  = 180U;
    /* TRISE = 36MHz * 1000ns + 1 = 37 */
    I2C1->TRISE = 37U;

    I2C1->CR1 |= I2C_CR1_PE;
}

uint8_t I2C1_Write(uint8_t addr, const uint8_t *data, uint32_t len) {
    uint32_t i;
    uint32_t dummy;

    /* START */
    I2C1->CR1 |= I2C_CR1_START;
    if (!wait_flag(&I2C1->SR1, I2C_SR1_SB)) return 0;

    /* Send address (write) */
    I2C1->DR = (uint8_t)(addr << 1);
    if (!wait_flag(&I2C1->SR1, I2C_SR1_ADDR)) { I2C1->CR1 |= I2C_CR1_STOP; return 0; }
    dummy = I2C1->SR2;   /* clear ADDR by reading SR2 */
    (void)dummy;

    /* Send data */
    for (i = 0; i < len; i++) {
        if (!wait_flag(&I2C1->SR1, I2C_SR1_TXE)) { I2C1->CR1 |= I2C_CR1_STOP; return 0; }
        I2C1->DR = data[i];
    }

    /* Wait BTF then STOP */
    if (!wait_flag(&I2C1->SR1, I2C_SR1_BTF)) { I2C1->CR1 |= I2C_CR1_STOP; return 0; }
    I2C1->CR1 |= I2C_CR1_STOP;
    return 1;
}
