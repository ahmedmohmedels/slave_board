#include "stm32f103xx.h"
#include "rcc.h"
#include "gpio.h"
#include "uart.h"
#include "delay.h"

int main(void) {
    /* System clock: 72MHz via PLL */
    RCC_Init();

    /* SysTick delay */
    Delay_Init();

    /* Enable GPIOC clock (onboard LED = PC13) */
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIO_PinMode(GPIOC, 13, GPIO_MODE_OUTPUT_PP_50MHZ);

    /* UART1 @ 115200 */
    UART1_Init(115200);
    UART_SendString(USART1, "STM32F103 Ready\r\n");

    while (1) {
        GPIO_WritePin(GPIOC, 13, 0);   /* LED ON  (active low) */
        Delay_ms(2000);
        GPIO_WritePin(GPIOC, 13, 1);   /* LED OFF */
        Delay_ms(2000);
    }
}
