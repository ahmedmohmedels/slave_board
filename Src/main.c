#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"

/*
 * Button-held LED dimmer
 *   LED    : PC13 (active LOW on Blue Pill)
 *   Button : PA0  (pull-up; press = LOW)
 *
 *   Held  -> LED breathes in/out continuously
 *   Release -> LED off immediately
 */

#define LED_PORT   GPIOC
#define LED_PIN    13U
#define BTN_PORT   GPIOA
#define BTN_PIN    0U

#define PWM_PERIOD_US  1000U   /* 1ms PWM period = 1kHz              */
#define STEP_COUNT     100U    /* 100 steps 0-100%                    */
#define STEP_CYCLES    10U     /* PWM cycles per brightness step      */
                               /* one full breath = 100*10*1ms = 1sec */

int main(void) {
    uint32_t duty   = 0;
    uint8_t  rising = 1;
    uint32_t cycle  = 0;
    uint32_t on_us, off_us;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIO_PinMode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(LED_PORT, LED_PIN, 1);  /* off */

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    GPIO_PinMode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(BTN_PORT, BTN_PIN, 1);  /* pull-up */

    while (1) {
        if (GPIO_ReadPin(BTN_PORT, BTN_PIN) == 0U) {
            /* Button held — run one PWM cycle */
            on_us  = duty * PWM_PERIOD_US / STEP_COUNT;
            off_us = PWM_PERIOD_US - on_us;

            if (on_us)  { GPIO_WritePin(LED_PORT, LED_PIN, 0); Delay_us(on_us);  }
            if (off_us) { GPIO_WritePin(LED_PORT, LED_PIN, 1); Delay_us(off_us); }

            /* Advance brightness every STEP_CYCLES PWM cycles */
            cycle++;
            if (cycle >= STEP_CYCLES) {
                cycle = 0;
                if (rising) {
                    duty++;
                    if (duty >= STEP_COUNT) { duty = STEP_COUNT; rising = 0; }
                } else {
                    if (duty == 0) { rising = 1; }
                    else           { duty--;      }
                }
            }
        } else {
            /* Released */
            GPIO_WritePin(LED_PORT, LED_PIN, 1);
            duty   = 0;
            rising = 1;
            cycle  = 0;
        }
    }
}
