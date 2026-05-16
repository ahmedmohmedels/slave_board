#include "protocol.h"
#include "rs485.h"
#include "delay.h"

/* ── CRC ─────────────────────────────────────────────────────────────────── */

uint8_t Proto_CRC8(const uint8_t *buf, uint32_t len) {
    uint8_t crc = 0;
    for (uint32_t i = 0; i < len; i++) crc ^= buf[i];
    return crc;
}

/* ── Internal frame builder ──────────────────────────────────────────────── */

static void _send_frame(uint8_t cmd, uint8_t head_id,
                        const uint8_t *payload, uint8_t plen) {
    uint8_t frame[13];
    uint8_t idx = 0;

    frame[idx++] = PROTO_SOF;
    frame[idx++] = cmd;
    frame[idx++] = head_id;
    frame[idx++] = plen;
    for (uint8_t i = 0; i < plen; i++) frame[idx++] = payload[i];

    /* CRC covers cmd → last payload byte */
    frame[idx] = Proto_CRC8(&frame[1], 3U + plen);
    idx++;

    RS485_Send(frame, idx);
}

/* ── Public send functions ───────────────────────────────────────────────── */

void Proto_SendPing(uint8_t head_id) {
    _send_frame(CMD_PING, head_id, 0, 0);
}

void Proto_SendAnnounce(uint8_t head_id) {
    _send_frame(CMD_ANNOUNCE, head_id, 0, 0);
}

void Proto_SendAck(uint8_t head_id, uint8_t temp_c, uint8_t button) {
    uint8_t payload[ACK_PAYLOAD_LEN];
    payload[ACK_TEMP_IDX]   = temp_c;
    payload[ACK_BUTTON_IDX] = button;
    _send_frame(CMD_ACK, head_id, payload, ACK_PAYLOAD_LEN);
}

/* ── Receive ─────────────────────────────────────────────────────────────── */

uint8_t Proto_Receive(uint8_t *out_cmd, uint8_t *out_head_id,
                      uint8_t *out_payload, uint8_t *out_len) {
    uint32_t t_start;
    uint8_t  b;

    /* Helper: receive one byte with timeout */
#define RECV_BYTE(dst)                                  \
    do {                                                \
        t_start = Delay_GetTick();                      \
        while (!RS485_DataAvailable()) {                \
            if ((Delay_GetTick() - t_start) >= PROTO_TIMEOUT_MS) \
                return 0;                               \
        }                                               \
        (dst) = RS485_ReceiveByte();                    \
    } while (0)

    /* Wait for SOF */
    do {
        RECV_BYTE(b);
    } while (b != PROTO_SOF);

    uint8_t cmd, head_id, plen;
    uint8_t payload[8];

    RECV_BYTE(cmd);
    RECV_BYTE(head_id);
    RECV_BYTE(plen);

    if (plen > 8U) return 0;   /* sanity check */

    for (uint8_t i = 0; i < plen; i++) {
        RECV_BYTE(payload[i]);
    }

    uint8_t rx_crc;
    RECV_BYTE(rx_crc);

    /* Verify CRC */
    uint8_t crc_buf[12];
    crc_buf[0] = cmd;
    crc_buf[1] = head_id;
    crc_buf[2] = plen;
    for (uint8_t i = 0; i < plen; i++) crc_buf[3 + i] = payload[i];

    if (Proto_CRC8(crc_buf, 3U + plen) != rx_crc) return 0;

    *out_cmd     = cmd;
    *out_head_id = head_id;
    *out_len     = plen;
    for (uint8_t i = 0; i < plen; i++) out_payload[i] = payload[i];

    return 1;

#undef RECV_BYTE
}
