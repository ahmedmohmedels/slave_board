#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"
#include "i2c.h"
#include "lcd1602.h"

/* ── Pins ────────────────────────────────────────────────────────────────── */
#define ENC_CLK_PORT  GPIOA
#define ENC_CLK_PIN   1U
#define ENC_DT_PORT   GPIOA
#define ENC_DT_PIN    2U
#define ENC_SW_PORT   GPIOB
#define ENC_SW_PIN    0U
#define BUZ_PORT      GPIOB
#define BUZ_PIN       1U
#define PWM_PORT      GPIOA
#define PWM_PIN       6U

#define DEBOUNCE_MS    30U
#define LONG_PRESS_MS  2000U

/* ── PWM ─────────────────────────────────────────────────────────────────── */
#define PWM_ARR  999U
#define PWM_PSC  71U

static void pwm_init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;
    GPIO_PinMode(PWM_PORT, PWM_PIN, GPIO_MODE_AF_PP_50MHZ);
    TIM3->PSC   = PWM_PSC;
    TIM3->ARR   = PWM_ARR;
    TIM3->CCR1  = 0;
    TIM3->CCMR1 = (6U << 4) | (1U << 3);
    TIM3->CCER  = (1U << 0);
    TIM3->CR1   = (1U << 0);
}
static void pwm_set(uint32_t d) { TIM3->CCR1 = d; }
static void pwm_off(void)       { pwm_set(0); }

/* ── Buzzer ──────────────────────────────────────────────────────────────── */
static void beep(uint32_t dur_ms) {
    uint32_t i;
    uint32_t cycles = (dur_ms * 1000U) / 1000U;
    for (i = 0; i < cycles; i++) {
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 1); Delay_us(500);
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0); Delay_us(500);
    }
}

/* ── Encoder / Button ────────────────────────────────────────────────────── */
#define ENC_NONE  0
#define ENC_CW    1
#define ENC_CCW   2
#define BTN_NONE  0
#define BTN_SHORT 1
#define BTN_LONG  2


static uint8_t read_encoder(void) {
    static uint8_t state = 0;
    uint8_t clk = GPIO_ReadPin(ENC_CLK_PORT, ENC_CLK_PIN);
    uint8_t dt  = GPIO_ReadPin(ENC_DT_PORT,  ENC_DT_PIN);
    uint8_t result = ENC_NONE;

    /* Simple state machine: track CLK+DT transitions
     * state encodes last {CLK,DT} as bits [1:0] */
    uint8_t now = (uint8_t)((clk << 1) | dt);
    uint8_t prev = state;
    state = now;

    /* CW sequence:  11->01->00->10->11
     * CCW sequence: 11->10->00->01->11 */
    if      (prev == 0x3 && now == 0x1) result = ENC_CW;
    else if (prev == 0x1 && now == 0x0) result = ENC_CW;
    else if (prev == 0x0 && now == 0x2) result = ENC_CW;
    else if (prev == 0x2 && now == 0x3) result = ENC_CW;
    else if (prev == 0x3 && now == 0x2) result = ENC_CCW;
    else if (prev == 0x2 && now == 0x0) result = ENC_CCW;
    else if (prev == 0x0 && now == 0x1) result = ENC_CCW;
    else if (prev == 0x1 && now == 0x3) result = ENC_CCW;

    return result;
}

static uint8_t read_button(void) {
    uint32_t held;
    if (GPIO_ReadPin(ENC_SW_PORT, ENC_SW_PIN) != 0U) return BTN_NONE;
    Delay_ms(DEBOUNCE_MS);
    if (GPIO_ReadPin(ENC_SW_PORT, ENC_SW_PIN) != 0U) return BTN_NONE;
    held = 0;
    while (GPIO_ReadPin(ENC_SW_PORT, ENC_SW_PIN) == 0U) { Delay_ms(10); held += 10; }
    Delay_ms(DEBOUNCE_MS);
    return (held >= LONG_PRESS_MS) ? BTN_LONG : BTN_SHORT;
}

/* ── Menu data ───────────────────────────────────────────────────────────── */
#define MODE_CONT   0U
#define MODE_PULSED 1U
static const char *mode_strs[2] = {"Contin","Pulsed"};
#define MODE_COUNT  2U

static const uint16_t freq_on_ms[6]  = {250, 333, 500, 1000, 1000, 1000};
static const uint16_t freq_off_ms[6] = {1000, 1000, 1000, 500, 333, 250};
static const char    *freq_strs[6]   = {"  1:4 ","  1:3 ","  1:2 ","  2:1 ","  3:1 ","  4:1 "};
#define FREQ_COUNT  6U

#define TIME_MIN  1U
#define TIME_MAX  60U

/* ── Display helpers ─────────────────────────────────────────────────────── */
static char s_buf[8];

static void u8_to_str(uint8_t v, char *buf) {
    if (v >= 10U) {
        buf[0] = (char)('0' + v / 10U);
        buf[1] = (char)('0' + v % 10U);
        buf[2] = '\0';
    } else {
        buf[0] = ' ';
        buf[1] = (char)('0' + v);
        buf[2] = '\0';
    }
}

static void print_cell(const char *label, uint8_t sel) {
    if (sel) { LCD_Print("["); LCD_Print(label); LCD_Print("]"); }
    else     { LCD_Print(" "); LCD_Print(label); LCD_Print(" "); }
}

/* Build " XX min" string into s_buf */
static const char *time_label(uint8_t mins) {
    u8_to_str(mins, s_buf);
    s_buf[2] = ' '; s_buf[3] = 'm'; s_buf[4] = 'i'; s_buf[5] = 'n'; s_buf[6] = '\0';
    return s_buf;
}

#define CELL_MODE   0U
#define CELL_FREQ   1U
#define CELL_TIME   2U
#define CELL_START  3U
#define IDLE_CELLS  4U

static void show_idle(uint8_t sel, uint8_t mode_i, uint8_t freq_i, uint8_t time_min) {
    LCD_Clear();
    LCD_SetCursor(0, 0); print_cell(mode_strs[mode_i],   sel == CELL_MODE);
    LCD_SetCursor(0, 8); print_cell(freq_strs[freq_i],   sel == CELL_FREQ);
    LCD_SetCursor(1, 0); print_cell(time_label(time_min),sel == CELL_TIME);
    LCD_SetCursor(1, 8); print_cell("START ", sel == CELL_START);
}

static void show_set_time(uint8_t mins) {
    LCD_Clear();
    LCD_SetCursor(0, 3); LCD_Print("Set Time:");
    LCD_SetCursor(1, 4);
    u8_to_str(mins, s_buf); LCD_Print(s_buf);
    LCD_Print(" min  ");
}

static void show_sub(const char **items, uint8_t count, uint8_t sel) {
    uint8_t top = (sel / 2U) * 2U;
    if (top + 1U >= count && count >= 2U) top = (uint8_t)(count - 2U);
    LCD_Clear();
    LCD_SetCursor(0, 4); print_cell(items[top], sel == top);
    if ((uint8_t)(top + 1U) < count) {
        LCD_SetCursor(1, 4); print_cell(items[top + 1U], sel == (uint8_t)(top + 1U));
    }
}

static void show_running(uint8_t mode_i, uint32_t rem_sec) {
    uint8_t mm = (uint8_t)(rem_sec / 60U);
    uint8_t ss = (uint8_t)(rem_sec % 60U);
    char buf[3];
    LCD_SetCursor(0, 0); LCD_Print("Mode:"); LCD_Print(mode_strs[mode_i]); LCD_Print("  ");
    LCD_SetCursor(1, 0);
    u8_to_str(mm, buf); LCD_Print(buf); LCD_Print(":");
    u8_to_str(ss, buf);
    if (buf[0] == ' ') buf[0] = '0';   /* ensure 00:05 not 00: 5 */
    LCD_Print(buf); LCD_Print("  ");
    LCD_SetCursor(1, 8); LCD_Print(" STOP  ");
}

/* ── Main ────────────────────────────────────────────────────────────────── */
int main(void) {
    uint8_t  mode_sel  = 0;
    uint8_t  freq_sel  = 0;
    uint8_t  time_min  = 5;    /* 1–60, direct minutes */
    uint8_t  idle_sel  = CELL_MODE;
    uint8_t  in_sub    = 0;
    uint8_t  sub_sel   = 0;
    uint8_t  set_time  = 0;    /* 1 = time adjust screen active */
    uint8_t  running   = 0;
    uint32_t rem_sec   = 0;
    uint32_t last_sec  = 0;
    uint32_t pulse_t   = 0;
    uint8_t  pulse_on  = 1;
    uint8_t  enc;
    uint8_t  btn;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN;

    GPIO_PinMode(ENC_CLK_PORT, ENC_CLK_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_CLK_PORT, ENC_CLK_PIN, 1);
    GPIO_PinMode(ENC_DT_PORT,  ENC_DT_PIN,  GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_DT_PORT,  ENC_DT_PIN,  1);
    GPIO_PinMode(ENC_SW_PORT,  ENC_SW_PIN,  GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_SW_PORT,  ENC_SW_PIN,  1);
    GPIO_PinMode(BUZ_PORT, BUZ_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);

    pwm_init();
    I2C1_Init();
    LCD_Init();
    show_idle(idle_sel, mode_sel, freq_sel, time_min);

    while (1) {

        /* ── Running ──────────────────────────────────────────────────── */
        if (running) {
            uint32_t now = Delay_GetTick();
            if ((now - last_sec) >= 1000U) {
                last_sec = now;
                if (rem_sec > 0U) rem_sec--;
                show_running(mode_sel, rem_sec);
            }
            if (rem_sec == 0U) {
                running = 0; pwm_off(); beep(500);
                show_idle(idle_sel, mode_sel, freq_sel, time_min);
                continue;
            }
            if (mode_sel == MODE_CONT) {
                pwm_set(1000);
            } else {
                uint32_t period = pulse_on
                    ? (uint32_t)freq_on_ms[freq_sel]
                    : (uint32_t)freq_off_ms[freq_sel];
                if ((now - pulse_t) >= period) {
                    pulse_t = now; pulse_on = !pulse_on;
                    pwm_set(pulse_on ? 1000U : 0U);
                }
            }
            btn = read_button();
            if (btn == BTN_SHORT) {
                running = 0; pwm_off(); beep(200);
                show_idle(idle_sel, mode_sel, freq_sel, time_min);
            }
            continue;
        }

        /* ── Set time screen ──────────────────────────────────────────── */
        if (set_time) {
            enc = read_encoder();
            if (enc == ENC_CW) {
                if (time_min < TIME_MAX) time_min++;
                show_set_time(time_min);
            } else if (enc == ENC_CCW) {
                if (time_min > TIME_MIN) time_min--;
                show_set_time(time_min);
            } else {
                btn = read_button();
                if (btn == BTN_SHORT || btn == BTN_LONG) {
                    set_time = 0; beep(100);
                    show_idle(idle_sel, mode_sel, freq_sel, time_min);
                }
            }
            continue;
        }

        /* ── Idle / sub-menu ──────────────────────────────────────────── */
        enc = read_encoder();
        btn = read_button();

        if (!in_sub) {
            if (enc == ENC_CW) {
                idle_sel = (uint8_t)((idle_sel + 1U) % IDLE_CELLS);
                beep(20); show_idle(idle_sel, mode_sel, freq_sel, time_min);
            } else if (enc == ENC_CCW) {
                idle_sel = (uint8_t)((idle_sel + IDLE_CELLS - 1U) % IDLE_CELLS);
                beep(20); show_idle(idle_sel, mode_sel, freq_sel, time_min);
            } else if (btn == BTN_SHORT) {
                if (idle_sel == CELL_START) {
                    rem_sec  = (uint32_t)time_min * 60U;
                    last_sec = Delay_GetTick();
                    pulse_t  = Delay_GetTick();
                    pulse_on = 1; running = 1; beep(300);
                    LCD_Clear(); show_running(mode_sel, rem_sec);
                } else if (idle_sel == CELL_TIME) {
                    set_time = 1; beep(100);
                    show_set_time(time_min);
                } else {
                    in_sub  = 1;
                    sub_sel = (idle_sel == CELL_MODE) ? mode_sel : freq_sel;
                    beep(100);
                    show_sub((idle_sel == CELL_MODE) ? mode_strs : freq_strs,
                             (idle_sel == CELL_MODE) ? MODE_COUNT : FREQ_COUNT,
                             sub_sel);
                }
            }
        } else {
            uint8_t        count = (idle_sel == CELL_MODE) ? MODE_COUNT : FREQ_COUNT;
            const char   **items = (idle_sel == CELL_MODE) ? mode_strs : freq_strs;
            if (enc == ENC_CW) {
                sub_sel = (uint8_t)((sub_sel + 1U) % count);
                beep(20); show_sub(items, count, sub_sel);
            } else if (enc == ENC_CCW) {
                sub_sel = (uint8_t)((sub_sel + count - 1U) % count);
                beep(20); show_sub(items, count, sub_sel);
            } else if (btn == BTN_SHORT) {
                if (idle_sel == CELL_MODE) mode_sel = sub_sel;
                else                       freq_sel = sub_sel;
                in_sub = 0; beep(100);
                show_idle(idle_sel, mode_sel, freq_sel, time_min);
            } else if (btn == BTN_LONG) {
                in_sub = 0; beep(150);
                show_idle(idle_sel, mode_sel, freq_sel, time_min);
            }
        }
    }
}
