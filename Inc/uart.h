#ifndef UART_H
#define UART_H

#include "stm32f103xx.h"

void UART1_Init(uint32_t baud);
void UART2_Init(uint32_t baud);
void UART_SendChar(USART_TypeDef *USARTx, char c);
void UART_SendString(USART_TypeDef *USARTx, const char *str);
char UART_ReceiveChar(USART_TypeDef *USARTx);

#endif /* UART_H */
