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

    uint32_t duty;

    while (1) {
        /* 0 to 100 in 2 sec */
        for (duty = 0; duty <= 100; duty++) {
            GPIO_WritePin(GPIOC, 13, 0);  /* ON */
            Delay_us(duty * 10);
            GPIO_WritePin(GPIOC, 13, 1);  /* OFF */
            Delay_us((100 - duty) * 10);
        }
        /* 100 to 0 in 2 sec */
        for (duty = 100; duty > 0; duty--) {
            GPIO_WritePin(GPIOC, 13, 0);
            Delay_us(duty * 10);
            GPIO_WritePin(GPIOC, 13, 1);
            Delay_us((100 - duty) * 10);
        }
    }
}
