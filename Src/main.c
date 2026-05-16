#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"

/*
 * Button-held LED dimmer
 *   LED    : PC13 (active LOW on Blue Pill)
 *   Button : PA0  (pulled up internally; press = LOW)
 *
 * Behaviour:
 *   - Button held  → LED breathes (fades in then out, repeats)
 *   - Button release → LED off immediately
 *   - Debounce: 20ms
 */

#define LED_PORT    GPIOC
#define LED_PIN     13U

#define BTN_PORT    GPIOA
#define BTN_PIN     0U

#define DEBOUNCE_MS 20U
#define PWM_STEPS   100U    /* 0–100 duty steps                */
#define STEP_US     100U    /* period per PWM cycle = 10ms     */

/* Returns 1 if button is currently pressed (debounced) */
static uint8_t button_pressed(void) {
    if (GPIO_ReadPin(BTN_PORT, BTN_PIN) != 0U) return 0;   /* not pressed */
    Delay_ms(DEBOUNCE_MS);
    return (GPIO_ReadPin(BTN_PORT, BTN_PIN) == 0U) ? 1U : 0U;
}

/* Software PWM: one full cycle at given duty (0–100), active LOW */
static void pwm_cycle(uint32_t duty) {
    uint32_t on  = duty * STEP_US / PWM_STEPS;
    uint32_t off = STEP_US - on;

    if (on)  { GPIO_WritePin(LED_PORT, LED_PIN, 0); Delay_us(on);  }
    if (off) { GPIO_WritePin(LED_PORT, LED_PIN, 1); Delay_us(off); }
}

int main(void) {
    uint32_t duty  = 0;
    uint8_t  rising = 1;   /* 1 = fade in, 0 = fade out */

    Delay_Init();

    /* LED pin */
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIO_PinMode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(LED_PORT, LED_PIN, 1);   /* off */

    /* Button pin — input pull-up (CNF=10, ODR=1) */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    GPIO_PinMode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(BTN_PORT, BTN_PIN, 1);   /* ODR=1 → pull-up */

    while (1) {
        if (button_pressed()) {
            /* One PWM cycle at current duty */
            pwm_cycle(duty);

            /* Advance duty for next cycle */
            if (rising) {
                duty++;
                if (duty >= PWM_STEPS) { duty = PWM_STEPS; rising = 0; }
            } else {
                if (duty == 0) { rising = 1; }
                else duty--;
            }
        } else {
            /* Released — LED off, reset dim state */
            GPIO_WritePin(LED_PORT, LED_PIN, 1);
            duty  = 0;
            rising = 1;
        }
    }
}
