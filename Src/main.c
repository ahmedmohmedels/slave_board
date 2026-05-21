#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"
#include "uart.h"

/*
 * Slave board
 *   Button : PB0 (pull-up, press = LOW)
 *   UART1  : PA9=TX, PA10=RX @ 9600 baud
 *
 *   Short press  → send 'P' (pressed)
 *   Release      → send 'R' (released)
 */

#define BTN_PORT     GPIOB
#define BTN_PIN      0U
#define DEBOUNCE_MS  30U

#define MSG_PRESSED  'P'
#define MSG_RELEASED 'R'

int main(void) {
    uint8_t btn_last = 1;
    uint8_t btn_now;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;

    GPIO_PinMode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(BTN_PORT, BTN_PIN, 1);

    UART1_Init(9600);

    while (1) {
        btn_now = GPIO_ReadPin(BTN_PORT, BTN_PIN);

        if (btn_now != btn_last) {
            Delay_ms(DEBOUNCE_MS);
            btn_now = GPIO_ReadPin(BTN_PORT, BTN_PIN);

            if (btn_now != btn_last) {
                btn_last = btn_now;
                if (btn_now == 0U)
                    UART_SendChar(USART1, MSG_PRESSED);
                else
                    UART_SendChar(USART1, MSG_RELEASED);
            }
        }
    }
}
