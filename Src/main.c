#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"

/* SystemInit() is called by startup before main() — clock is 72MHz */

int main(void) {
    Delay_Init();

    /* Enable GPIOC clock */
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;

    /* PC13 = onboard LED, output push-pull */
    GPIO_PinMode(GPIOC, 13, GPIO_MODE_OUTPUT_PP_50MHZ);

    while (1) {
        GPIO_WritePin(GPIOC, 13, 0);   /* LED ON  (active low) */
        Delay_ms(2000);
        GPIO_WritePin(GPIOC, 13, 1);   /* LED OFF */
        Delay_ms(2000);
    }
}
