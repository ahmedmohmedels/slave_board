#include "uart.h"
#include "gpio.h"

/* USART SR bits */
#define USART_SR_TXE    (1U << 7)
#define USART_SR_RXNE   (1U << 5)
#define USART_CR1_UE    (1U << 13)
#define USART_CR1_TE    (1U << 3)
#define USART_CR1_RE    (1U << 2)

void UART1_Init(uint32_t baud) {
    /* Enable clocks: GPIOA + AFIO + USART1 */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;

    /* PA9 = TX (AF PP), PA10 = RX (input float) */
    GPIO_PinMode(GPIOA, 9,  GPIO_MODE_AF_PP_50MHZ);
    GPIO_PinMode(GPIOA, 10, GPIO_MODE_INPUT_FLOAT);

    /* Baud rate: USART1 on APB2 @ 72MHz */
    USART1->BRR = 72000000U / baud;

    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void UART2_Init(uint32_t baud) {
    /* Enable clocks: GPIOA + AFIO + USART2 */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    /* PA2 = TX (AF PP), PA3 = RX (input float) */
    GPIO_PinMode(GPIOA, 2, GPIO_MODE_AF_PP_50MHZ);
    GPIO_PinMode(GPIOA, 3, GPIO_MODE_INPUT_FLOAT);

    /* Baud rate: USART2 on APB1 @ 36MHz */
    USART2->BRR = 36000000U / baud;

    USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void UART_SendChar(USART_TypeDef *USARTx, char c) {
    while (!(USARTx->SR & USART_SR_TXE));
    USARTx->DR = (uint8_t)c;
}

void UART_SendString(USART_TypeDef *USARTx, const char *str) {
    while (*str)
        UART_SendChar(USARTx, *str++);
}

char UART_ReceiveChar(USART_TypeDef *USARTx) {
    while (!(USARTx->SR & USART_SR_RXNE));
    return (char)USARTx->DR;
}
