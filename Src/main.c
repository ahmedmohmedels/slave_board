#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"

#define LED_PORT   GPIOC
#define LED_PIN    13U
#define BTN_PORT   GPIOA
#define BTN_PIN    0U

int main(void) {
    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIO_PinMode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(LED_PORT, LED_PIN, 1);  /* off */

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    GPIO_PinMode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(BTN_PORT, BTN_PIN, 1);  /* pull-up */

    while (1) {
        /* Button pressed (PA0 = LOW) -> LED ON, else OFF */
        if (GPIO_ReadPin(BTN_PORT, BTN_PIN) == 0U)
            GPIO_WritePin(LED_PORT, LED_PIN, 0);  /* ON  */
        else
            GPIO_WritePin(LED_PORT, LED_PIN, 1);  /* OFF */
    }
}
