#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"
#include "rs485.h"
#include "protocol.h"

/* PC13 = heartbeat LED (active low on Blue Pill) */
#define LED_PORT    GPIOC
#define LED_PIN     13U

/* Head status table */
static HeadStatus_t heads[2];   /* index 0 = Head1, index 1 = Head2 */

static void handle_incoming(void) {
    uint8_t cmd, head_id, payload[8], plen;

    if (!RS485_DataAvailable()) return;

    if (!Proto_Receive(&cmd, &head_id, payload, &plen)) return;

    uint8_t idx = (head_id == HEAD_ID_1) ? 0U : 1U;

    if (cmd == CMD_ANNOUNCE) {
        heads[idx].head_id    = head_id;
        heads[idx].registered = 1;
        heads[idx].missed_pings = 0;
    } else if (cmd == CMD_ACK) {
        heads[idx].missed_pings  = 0;
        if (plen >= ACK_PAYLOAD_LEN) {
            heads[idx].last_temp    = payload[ACK_TEMP_IDX];
            heads[idx].button_state = payload[ACK_BUTTON_IDX];
        }
    }
}

static uint8_t session_active = 0;

static void ping_task(void) {
    static uint32_t last_ping = 0;

    if ((Delay_GetTick() - last_ping) < PING_INTERVAL_MS) return;
    last_ping = Delay_GetTick();

    for (uint8_t i = 0; i < 2U; i++) {
        if (!heads[i].registered) continue;

        Proto_SendPing(heads[i].head_id);
        heads[i].missed_pings++;

        if (heads[i].missed_pings >= MAX_MISSED_PINGS) {
            /* Head absent — stop session */
            session_active = 0;
            /* TODO: trigger alarm / notify DWIN display */
        }
    }
}

int main(void) {
    Delay_Init();   /* Must call first — enables 1ms SysTick ISR */

    /* Heartbeat LED */
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIO_PinMode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);

    /* RS485 bus @ 9600 baud (suitable for 2-head sensor data) */
    RS485_Init(9600);

    /* Main loop */
    uint32_t last_blink = 0;

    while (1) {
        /* Heartbeat: blink PC13 every 500ms = system not stuck */
        if ((Delay_GetTick() - last_blink) >= 500U) {
            last_blink = Delay_GetTick();
            GPIO_TogglePin(LED_PORT, LED_PIN);
        }

        handle_incoming();
        ping_task();
    }
}
