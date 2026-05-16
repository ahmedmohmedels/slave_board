#include "rs485.h"
#include "gpio.h"
#include "uart.h"

#define SR_TXE   (1U << 7)
#define SR_TC    (1U << 6)
#define SR_RXNE  (1U << 5)

static void _tx_mode(void) {
    GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, 1);
}

static void _rx_mode(void) {
    while (!(USART2->SR & SR_TC));
    GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, 0);
}

void RS485_Init(uint32_t baud) {
    UART2_Init(baud);
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    GPIO_PinMode(RS485_DE_PORT, RS485_DE_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    _rx_mode();
}

void RS485_SendByte(uint8_t byte) {
    _tx_mode();
    while (!(USART2->SR & SR_TXE));
    USART2->DR = byte;
    _rx_mode();
}

void RS485_Send(const uint8_t *data, uint32_t len) {
    uint32_t i;
    _tx_mode();
    for (i = 0; i < len; i++) {
        while (!(USART2->SR & SR_TXE));
        USART2->DR = data[i];
    }
    _rx_mode();
}

uint8_t RS485_ReceiveByte(void) {
    while (!(USART2->SR & SR_RXNE));
    return (uint8_t)USART2->DR;
}

uint8_t RS485_DataAvailable(void) {
    return (USART2->SR & SR_RXNE) ? 1U : 0U;
}
