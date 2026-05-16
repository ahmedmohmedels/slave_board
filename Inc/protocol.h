#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

/*
 * RS485 packet protocol — Main Board <-> Head Boards
 *
 * Frame format:
 *   [SOF][CMD][HEAD_ID][PAYLOAD_LEN][PAYLOAD...][CRC8]
 *
 *   SOF         = 0xAA  (start of frame)
 *   CMD         = command byte (see below)
 *   HEAD_ID     = 0x01 or 0x02
 *   PAYLOAD_LEN = number of payload bytes (0-8)
 *   CRC8        = XOR of all bytes from CMD to last payload byte
 *
 * Max frame size: 1+1+1+1+8+1 = 13 bytes
 */

#define PROTO_SOF           0xAAU
#define PROTO_TIMEOUT_MS    200U    /* per-byte receive timeout */

/* Commands */
#define CMD_ANNOUNCE        0x01U   /* Head → Main:  head announces itself on boot */
#define CMD_PING            0x02U   /* Main → Head:  keepalive request             */
#define CMD_ACK             0x03U   /* Head → Main:  keepalive reply + sensor data */
#define CMD_STOP            0x04U   /* Main → Head:  (future) emergency stop       */

/* Head IDs */
#define HEAD_ID_1           0x01U
#define HEAD_ID_2           0x02U

/* Session watchdog */
#define PING_INTERVAL_MS    5000U
#define MAX_MISSED_PINGS    3U

/* ACK payload indices */
#define ACK_TEMP_IDX        0U      /* uint8_t temperature in °C (LM35 scaled) */
#define ACK_BUTTON_IDX      1U      /* 0=released, 1=pressed                   */
#define ACK_PAYLOAD_LEN     2U

/* Announce payload: none (head ID is in the frame header) */

typedef struct {
    uint8_t head_id;
    uint8_t registered;         /* 1 = head announced itself */
    uint8_t missed_pings;
    uint8_t last_temp;          /* °C */
    uint8_t button_state;
} HeadStatus_t;

/* Build and send a PING to a specific head */
void Proto_SendPing(uint8_t head_id);

/* Build and send an ANNOUNCE (used by head firmware) */
void Proto_SendAnnounce(uint8_t head_id);

/* Build and send an ACK with sensor data (used by head firmware) */
void Proto_SendAck(uint8_t head_id, uint8_t temp_c, uint8_t button);

/*
 * Attempt to receive one complete frame with timeout.
 * Returns 1 on success, 0 on timeout or bad CRC.
 * Decoded fields written to out_* parameters.
 */
uint8_t Proto_Receive(uint8_t *out_cmd, uint8_t *out_head_id,
                      uint8_t *out_payload, uint8_t *out_len);

/* Utility: compute CRC8 (XOR) over a buffer */
uint8_t Proto_CRC8(const uint8_t *buf, uint32_t len);

#endif /* PROTOCOL_H */
