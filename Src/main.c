#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"

#define ENC_CLK_PORT  GPIOA
#define ENC_CLK_PIN   1U
#define ENC_DT_PORT   GPIOA
#define ENC_DT_PIN    2U
#define LED_PORT      GPIOC
#define LED_PIN       13U

int main(void) {
    uint8_t clk_now;
    uint8_t clk_last;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPCEN;

    GPIO_PinMode(ENC_CLK_PORT, ENC_CLK_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_CLK_PORT, ENC_CLK_PIN, 1);
    GPIO_PinMode(ENC_DT_PORT,  ENC_DT_PIN,  GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_DT_PORT,  ENC_DT_PIN,  1);

    GPIO_PinMode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(LED_PORT, LED_PIN, 1);

    clk_last = GPIO_ReadPin(ENC_CLK_PORT, ENC_CLK_PIN);

    while (1) {
        clk_now = GPIO_ReadPin(ENC_CLK_PORT, ENC_CLK_PIN);
        if (clk_now != clk_last) {
            Delay_ms(5);  /* debounce */
            clk_now = GPIO_ReadPin(ENC_CLK_PORT, ENC_CLK_PIN);
            if (clk_now != clk_last) {
                GPIO_TogglePin(LED_PORT, LED_PIN);
                clk_last = clk_now;
            }
        }
    }
}
