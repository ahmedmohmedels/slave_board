#ifndef RS485_H
#define RS485_H

#include "stm32f103xx.h"
#include <stdint.h>

/*
 * RS485 driver — MAX485 on USART2
 *   PA2 = TX (DI)
 *   PA3 = RX (RO)
 *   PA4 = DE/RE direction control (HIGH = transmit, LOW = receive)
 */

#define RS485_DE_PORT   GPIOA
#define RS485_DE_PIN    4U

void  RS485_Init(uint32_t baud);
void  RS485_SendByte(uint8_t byte);
void  RS485_Send(const uint8_t *data, uint32_t len);
uint8_t RS485_ReceiveByte(void);
uint8_t RS485_DataAvailable(void);

#endif /* RS485_H */
