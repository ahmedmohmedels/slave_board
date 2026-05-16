#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"

/*
 * Button PB0 held:
 *   PC13 LED  - breathes (soft PWM)
 *   PB1  Buzzer - tone dims from 2000Hz down to 200Hz as duty rises
 * Release: both off
 */

#define LED_PORT   GPIOC
#define LED_PIN    13U
#define BTN_PORT   GPIOB
#define BTN_PIN    0U
#define BUZ_PORT   GPIOB
#define BUZ_PIN    1U

#define STEP_COUNT    100U
#define STEP_CYCLES   3U

/* Each "tick" = 50us. PWM period = 50us * STEP_COUNT = 5ms */
#define TICK_US       50U

/* Buzzer: 2000Hz at duty=0 -> 200Hz at duty=100
 * half_period_us = 500000/freq
 * at 2000Hz -> 250us -> 5 ticks
 * at  200Hz -> 2500us -> 50 ticks
 */
#define BUZ_TICKS_MIN  5U    /* high freq */
#define BUZ_TICKS_MAX  50U   /* low freq  */

int main(void) {
    uint32_t duty      = 0;
    uint8_t  rising    = 1;
    uint32_t cycle     = 0;
    uint32_t buz_tick  = 0;
    uint32_t buz_half;         /* half-period in ticks */
    uint32_t t;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIO_PinMode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(LED_PORT, LED_PIN, 1);

    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    GPIO_PinMode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(BTN_PORT, BTN_PIN, 1);
    GPIO_PinMode(BUZ_PORT, BUZ_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);

    while (1) {
        if (GPIO_ReadPin(BTN_PORT, BTN_PIN) == 0U) {

            /* buzzer half-period grows as duty rises (freq drops) */
            buz_half = BUZ_TICKS_MIN + (BUZ_TICKS_MAX - BUZ_TICKS_MIN) * duty / STEP_COUNT;

            /* run one PWM period tick by tick */
            for (t = 0; t < STEP_COUNT; t++) {
                /* LED: on for first 'duty' ticks, off for rest */
                if (t < duty) GPIO_WritePin(LED_PORT, LED_PIN, 0);
                else          GPIO_WritePin(LED_PORT, LED_PIN, 1);

                /* Buzzer: toggle every buz_half ticks */
                buz_tick++;
                if (buz_tick >= buz_half) {
                    buz_tick = 0;
                    GPIO_TogglePin(BUZ_PORT, BUZ_PIN);
                }

                Delay_us(TICK_US);
            }

            /* advance brightness */
            cycle++;
            if (cycle >= STEP_CYCLES) {
                cycle = 0;
                if (rising) {
                    duty++;
                    if (duty >= STEP_COUNT) { duty = STEP_COUNT; rising = 0; }
                } else {
                    if (duty == 0) rising = 1;
                    else           duty--;
                }
            }

        } else {
            GPIO_WritePin(LED_PORT, LED_PIN, 1);
            GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);
            duty     = 0;
            rising   = 1;
            cycle    = 0;
            buz_tick = 0;
        }
    }
}
