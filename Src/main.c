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

    /* Morse timing */
    #define DOT     200
    #define DASH    600
    #define SYM_GAP 200   /* gap between symbols */
    #define LET_GAP 600   /* gap between letters  */
    #define WORD_GAP 1400 /* gap between SOS repeats */

    #define LED_ON  GPIO_WritePin(GPIOC, 13, 0)
    #define LED_OFF GPIO_WritePin(GPIOC, 13, 1)

    while (1) {
        /* S: ... */
        LED_ON; Delay_ms(DOT);  LED_OFF; Delay_ms(SYM_GAP);
        LED_ON; Delay_ms(DOT);  LED_OFF; Delay_ms(SYM_GAP);
        LED_ON; Delay_ms(DOT);  LED_OFF; Delay_ms(LET_GAP);

        /* O: --- */
        LED_ON; Delay_ms(DASH); LED_OFF; Delay_ms(SYM_GAP);
        LED_ON; Delay_ms(DASH); LED_OFF; Delay_ms(SYM_GAP);
        LED_ON; Delay_ms(DASH); LED_OFF; Delay_ms(LET_GAP);

        /* S: ... */
        LED_ON; Delay_ms(DOT);  LED_OFF; Delay_ms(SYM_GAP);
        LED_ON; Delay_ms(DOT);  LED_OFF; Delay_ms(SYM_GAP);
        LED_ON; Delay_ms(DOT);  LED_OFF; Delay_ms(WORD_GAP);
    }
}
