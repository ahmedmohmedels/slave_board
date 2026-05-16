#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"

/*
 * Button PB0 held:
 *   1. Buzzer "says" PHYSIOFIX in robotic tones (one time)
 *   2. Then LED breathes + buzzer dims frequency continuously
 * Release: both off, resets
 */

#define LED_PORT   GPIOC
#define LED_PIN    13U
#define BTN_PORT   GPIOB
#define BTN_PIN    0U
#define BUZ_PORT   GPIOB
#define BUZ_PIN    1U

#define STEP_COUNT    100U
#define STEP_CYCLES   2U
#define TICK_US       50U
#define BUZ_TICKS_MIN 5U
#define BUZ_TICKS_MAX 50U

/* Play a tone: freq in Hz, duration in ms */
static void buzz_tone(uint32_t freq, uint32_t dur_ms) {
    uint32_t half_us = 500000U / freq;
    uint32_t cycles  = (dur_ms * 1000U) / (half_us * 2U);
    uint32_t i;
    for (i = 0; i < cycles; i++) {
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 1);
        Delay_us(half_us);
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);
        Delay_us(half_us);
    }
}

static void buzz_gap(uint32_t ms) {
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);
    Delay_ms(ms);
}

/*
 * Robotic letter map — each letter = short sequence of tones
 * Two tones per letter: pitch encodes the letter, slight variation = robotic feel
 */
static void say_physiofix(void) {
    /* P */ buzz_tone(600, 80);  buzz_gap(40); buzz_tone(900, 60);  buzz_gap(80);
    /* H */ buzz_tone(700, 60);  buzz_gap(30); buzz_tone(700, 60);  buzz_gap(30); buzz_tone(700, 60); buzz_gap(80);
    /* Y */ buzz_tone(1100, 100); buzz_gap(30); buzz_tone(800, 60); buzz_gap(80);
    /* S */ buzz_tone(1300, 50); buzz_gap(20); buzz_tone(1300, 50); buzz_gap(20); buzz_tone(1300, 50); buzz_gap(80);
    /* I */ buzz_tone(1500, 120); buzz_gap(80);
    /* O */ buzz_tone(500, 180);  buzz_gap(80);
    /* F */ buzz_tone(900, 60);  buzz_gap(20); buzz_tone(900, 60);  buzz_gap(20); buzz_tone(1200, 80); buzz_gap(80);
    /* I */ buzz_tone(1500, 120); buzz_gap(80);
    /* X */ buzz_tone(1000, 80); buzz_gap(20); buzz_tone(600, 80);  buzz_gap(120);
}

int main(void) {
    uint32_t duty     = 0;
    uint8_t  rising   = 1;
    uint32_t cycle    = 0;
    uint32_t buz_tick = 0;
    uint32_t buz_half;
    uint32_t t;
    uint8_t  said     = 0;   /* 1 = already played the word */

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

            /* Say "PHYSIOFIX" once on first press */
            if (!said) {
                say_physiofix();
                said = 1;
            }

            /* LED + buzzer dim loop */
            buz_half = BUZ_TICKS_MIN + (BUZ_TICKS_MAX - BUZ_TICKS_MIN) * duty / STEP_COUNT;

            for (t = 0; t < STEP_COUNT; t++) {
                if (t < duty) GPIO_WritePin(LED_PORT, LED_PIN, 0);
                else          GPIO_WritePin(LED_PORT, LED_PIN, 1);

                buz_tick++;
                if (buz_tick >= buz_half) {
                    buz_tick = 0;
                    GPIO_TogglePin(BUZ_PORT, BUZ_PIN);
                }
                Delay_us(TICK_US);
            }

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
            said     = 0;   /* reset so it plays again next press */
        }
    }
}
