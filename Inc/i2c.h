#ifndef I2C_H
#define I2C_H

#include "stm32f103xx.h"

/* I2C1: PB6=SCL, PB7=SDA, 100kHz */
void    I2C1_Init(void);
uint8_t I2C1_Write(uint8_t addr, const uint8_t *data, uint32_t len);

#endif
