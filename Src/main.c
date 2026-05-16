#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"
#include "i2c.h"
#include "lcd1602.h"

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

static uint8_t buzz_tone(uint32_t freq, uint32_t dur_ms) {
    uint32_t half_us = 500000U / freq;
    uint32_t cycles  = (dur_ms * 1000U) / (half_us * 2U);
    uint32_t i;
    for (i = 0; i < cycles; i++) {
        if (GPIO_ReadPin(BTN_PORT, BTN_PIN) != 0U) return 0;
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 1);
        Delay_us(half_us);
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);
        Delay_us(half_us);
    }
    return 1;
}

static uint8_t buzz_gap(uint32_t ms) {
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);
    Delay_ms(ms);
    return (GPIO_ReadPin(BTN_PORT, BTN_PIN) == 0U) ? 1U : 0U;
}

#define PLAY(freq, dur)  if (!buzz_tone(freq, dur))  goto done
#define GAP(ms)          if (!buzz_gap(ms))           goto done

static uint8_t say_physiofix(void) {
    /* P */ PLAY(600,80);  GAP(40); PLAY(900,60);  GAP(80);
    /* H */ PLAY(700,60);  GAP(30); PLAY(700,60);  GAP(30); PLAY(700,60);  GAP(80);
    /* Y */ PLAY(1100,100);GAP(30); PLAY(800,60);  GAP(80);
    /* S */ PLAY(1300,50); GAP(20); PLAY(1300,50); GAP(20); PLAY(1300,50); GAP(80);
    /* I */ PLAY(1500,120);GAP(80);
    /* O */ PLAY(500,180); GAP(80);
    /* F */ PLAY(900,60);  GAP(20); PLAY(900,60);  GAP(20); PLAY(1200,80); GAP(80);
    /* I */ PLAY(1500,120);GAP(80);
    /* X */ PLAY(1000,80); GAP(20); PLAY(600,80);  GAP(120);
    return 1;
done:
    return 0;
}

int main(void) {
    uint32_t duty     = 0;
    uint8_t  rising   = 1;
    uint32_t cycle    = 0;
    uint32_t buz_tick = 0;
    uint32_t buz_half;
    uint32_t t;
    uint8_t  said     = 0;

    Delay_Init();

    /* LED */
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIO_PinMode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(LED_PORT, LED_PIN, 1);

    /* Button + Buzzer */
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    GPIO_PinMode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(BTN_PORT, BTN_PIN, 1);
    GPIO_PinMode(BUZ_PORT, BUZ_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);

    /* LCD */
    I2C1_Init();
    LCD_Init();
    LCD_SetCursor(0, 3);
    LCD_Print("PHYSIOFIX");
    LCD_SetCursor(1, 4);
    LCD_Print("v1.0");

    while (1) {
        if (GPIO_ReadPin(BTN_PORT, BTN_PIN) == 0U) {

            if (!said) {
                said = 1;
                if (!say_physiofix()) goto released;
            }

            buz_half = BUZ_TICKS_MIN + (BUZ_TICKS_MAX - BUZ_TICKS_MIN) * duty / STEP_COUNT;

            for (t = 0; t < STEP_COUNT; t++) {
                if (t < duty) GPIO_WritePin(LED_PORT, LED_PIN, 0);
                else          GPIO_WritePin(LED_PORT, LED_PIN, 1);
                buz_tick++;
                if (buz_tick >= buz_half) { buz_tick = 0; GPIO_TogglePin(BUZ_PORT, BUZ_PIN); }
                Delay_us(TICK_US);
            }

            cycle++;
            if (cycle >= STEP_CYCLES) {
                cycle = 0;
                if (rising) { duty++; if (duty >= STEP_COUNT) { duty = STEP_COUNT; rising = 0; } }
                else        { if (duty == 0) rising = 1; else duty--; }
            }

        } else {
released:
            GPIO_WritePin(LED_PORT, LED_PIN, 1);
            GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);
            duty = 0; rising = 1; cycle = 0; buz_tick = 0; said = 0;
        }
    }
}
