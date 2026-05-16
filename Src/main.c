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

/* ── Encoder ISR ─────────────────────────────────────────────────────────── */
static volatile int8_t enc_count = 0;

void EXTI1_IRQHandler(void) {
    static uint32_t last_time = 0;
    uint32_t now;
    if (EXTI->PR & (1U << 1)) {
        EXTI->PR = (1U << 1);
        now = Delay_GetTick();
        if ((now - last_time) < 5U) return;
        last_time = now;
        if (GPIO_ReadPin(ENC_DT_PORT, ENC_DT_PIN))
            enc_count++;
        else
            enc_count--;
    }
}

static int8_t enc_read(void) {
    int8_t v;
    __asm volatile ("cpsid i");
    v = enc_count; enc_count = 0;
    __asm volatile ("cpsie i");
    return v;
}

/* ── PWM ─────────────────────────────────────────────────────────────────── */
static void pwm_init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;
    GPIO_PinMode(PWM_PORT, PWM_PIN, GPIO_MODE_AF_PP_50MHZ);
    TIM3->PSC   = 71U;
    TIM3->ARR   = 999U;
    TIM3->CCR1  = 0;
    TIM3->CCMR1 = (6U << 4) | (1U << 3);
    TIM3->CCER  = (1U << 0);
    TIM3->CR1   = (1U << 0);
}
static void pwm_set_pct(uint8_t pct) { TIM3->CCR1 = (uint32_t)pct * 10U; }
static void pwm_off(void)            { TIM3->CCR1 = 0; }

/* ── Buzzer ──────────────────────────────────────────────────────────────── */
static void buzz_tone(uint32_t freq, uint32_t dur_ms) {
    uint32_t i;
    uint32_t half_us = 500000U / freq;
    uint32_t cycles  = (dur_ms * 1000U) / (half_us * 2U);
    for (i = 0; i < cycles; i++) {
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 1); Delay_us(half_us);
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0); Delay_us(half_us);
    }
}

static void beep(uint32_t dur_ms) { buzz_tone(1000, dur_ms); }

/* ── Button ──────────────────────────────────────────────────────────────── */
#define BTN_NONE  0
#define BTN_SHORT 1
#define BTN_LONG  2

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

/* All ratios share 300ms total period */
#define PULSE_PERIOD_MS  300U
/* on_ms = PULSE_PERIOD_MS * on_part / (on_part + off_part) */
static const uint16_t freq_on_ms[6]  = {50, 75, 100, 200, 225, 240};  /* 1:4..4:1 */
static const uint16_t freq_off_ms[6] = {250, 225, 200, 100, 75, 60};
static const char    *freq_strs[6]   = {"  1:4 ","  1:3 ","  1:2 ","  2:1 ","  3:1 ","  4:1 "};
#define FREQ_COUNT  6U

#define TIME_MIN  1U
#define TIME_MAX  60U
#define PWR_MIN   25U
#define PWR_MAX   100U

/* ── Display ─────────────────────────────────────────────────────────────── */
static char s_buf[8];

static void u8_to_str(uint8_t v, char *buf) {
    if (v >= 100U) { buf[0]=(char)('0'+v/100U); buf[1]=(char)('0'+(v%100U)/10U); buf[2]=(char)('0'+v%10U); buf[3]='\0'; }
    else if (v >= 10U) { buf[0]=' '; buf[1]=(char)('0'+v/10U); buf[2]=(char)('0'+v%10U); buf[3]='\0'; }
    else { buf[0]=' '; buf[1]=' '; buf[2]=(char)('0'+v); buf[3]='\0'; }
}

static void print_cell(const char *label, uint8_t sel) {
    if (sel) { LCD_Print("["); LCD_Print(label); LCD_Print("]"); }
    else     { LCD_Print(" "); LCD_Print(label); LCD_Print(" "); }
}

static const char *time_label(uint8_t mins) {
    u8_to_str(mins, s_buf);
    /* trim to 2 chars + " min" = 6 total */
    s_buf[0] = (mins >= 10U) ? (char)('0' + mins/10U) : ' ';
    s_buf[1] = (char)('0' + mins%10U);
    s_buf[2]=' '; s_buf[3]='m'; s_buf[4]='i'; s_buf[5]='n'; s_buf[6]='\0';
    return s_buf;
}

static const char *pwr_label(uint8_t pwr) {
    /* "XXX%  " = 6 chars */
    static char pb[7];
    if (pwr == 100U) { pb[0]='1'; pb[1]='0'; pb[2]='0'; }
    else             { pb[0]=' '; pb[1]=(char)('0'+pwr/10U); pb[2]=(char)('0'+pwr%10U); }
    pb[3]='%'; pb[4]=' '; pb[5]=' '; pb[6]='\0';
    return pb;
}

/* Idle screen:
 *  [MODE  ] POWER
 *   TIME    START  */
#define CELL_MODE   0U
#define CELL_POWER  1U
#define CELL_TIME   2U
#define CELL_START  3U
#define IDLE_CELLS  4U

static void show_idle(uint8_t sel, uint8_t mode_i, uint8_t pwr, uint8_t time_min, uint8_t freq_i) {
    char mode_buf[7];
    uint8_t j;
    /* build mode label: "Contin" or "Puls>1:4" → just show mode + freq if pulsed */
    if (mode_i == MODE_PULSED) {
        /* show "Pu 1:2" style in 6 chars */
        mode_buf[0]='P'; mode_buf[1]='u';
        mode_buf[2]=' ';
        /* copy freq ratio (4 chars from freq_strs, trimmed) */
        for (j = 0; j < 3U; j++) mode_buf[3+j] = freq_strs[freq_i][j+2];
        mode_buf[6]='\0';
    } else {
        for (j = 0; j < 6U; j++) mode_buf[j] = mode_strs[0][j];
        mode_buf[6]='\0';
    }
    LCD_Clear();
    LCD_SetCursor(0, 0); print_cell(mode_buf,          sel == CELL_MODE);
    LCD_SetCursor(0, 8); print_cell(pwr_label(pwr),    sel == CELL_POWER);
    LCD_SetCursor(1, 0); print_cell(time_label(time_min), sel == CELL_TIME);
    LCD_SetCursor(1, 8); print_cell("START ",           sel == CELL_START);
}

static void show_set_time(uint8_t mins) {
    LCD_Clear();
    LCD_SetCursor(0, 3); LCD_Print("Set Time:");
    LCD_SetCursor(1, 4);
    s_buf[0]=(mins>=10U)?(char)('0'+mins/10U):' ';
    s_buf[1]=(char)('0'+mins%10U);
    s_buf[2]=' '; s_buf[3]='m'; s_buf[4]='i'; s_buf[5]='n'; s_buf[6]='\0';
    LCD_Print(s_buf);
}

static void show_set_power(uint8_t pwr) {
    LCD_Clear();
    LCD_SetCursor(0, 3); LCD_Print("Set Power:");
    LCD_SetCursor(1, 5); LCD_Print(pwr_label(pwr));
}

static void show_sub(const char **items, uint8_t count, uint8_t sel) {
    uint8_t top = (sel / 2U) * 2U;
    if (top + 1U >= count && count >= 2U) top = (uint8_t)(count - 2U);
    LCD_Clear();
    LCD_SetCursor(0, 4); print_cell(items[top], sel == top);
    if ((uint8_t)(top+1U) < count) {
        LCD_SetCursor(1, 4); print_cell(items[top+1U], sel == (uint8_t)(top+1U));
    }
}

static void show_running(uint8_t mode_i, uint8_t pwr, uint32_t rem_sec) {
    uint8_t mm = (uint8_t)(rem_sec / 60U);
    uint8_t ss = (uint8_t)(rem_sec % 60U);
    char buf[4];
    LCD_SetCursor(0, 0);
    LCD_Print(mode_i == MODE_CONT ? "Cont " : "Puls ");
    LCD_Print(pwr_label(pwr));
    LCD_Print("  ");
    LCD_SetCursor(1, 0);
    buf[0]=(mm>=10U)?(char)('0'+mm/10U):'0'; buf[1]=(char)('0'+mm%10U); buf[2]=':'; buf[3]='\0'; LCD_Print(buf);
    buf[0]=(ss>=10U)?(char)('0'+ss/10U):'0'; buf[1]=(char)('0'+ss%10U); buf[2]='\0'; LCD_Print(buf);
    LCD_Print("  ");
    LCD_SetCursor(1, 8); LCD_Print(" STOP  ");
}

/* ── Main ────────────────────────────────────────────────────────────────── */
int main(void) {
    uint8_t  mode_sel  = MODE_CONT;
    uint8_t  freq_sel  = 0;
    uint8_t  time_min  = 5;
    uint8_t  pwr       = 100;
    uint8_t  idle_sel  = CELL_MODE;
    uint8_t  in_sub    = 0;     /* mode or freq submenu */
    uint8_t  sub_sel   = 0;
    uint8_t  set_time  = 0;
    uint8_t  set_power = 0;
    uint8_t  set_freq  = 0;     /* freq submenu after pulsed chosen */
    uint8_t  running   = 0;
    uint32_t rem_sec   = 0;
    uint32_t last_sec  = 0;
    uint32_t pulse_t   = 0;
    uint8_t  pulse_on  = 1;
    int8_t   enc;
    uint8_t  btn;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN |
                    RCC_APB2ENR_IOPCEN  | RCC_APB2ENR_AFIOEN;

    GPIO_PinMode(ENC_CLK_PORT, ENC_CLK_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_CLK_PORT, ENC_CLK_PIN, 1);
    GPIO_PinMode(ENC_DT_PORT,  ENC_DT_PIN,  GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_DT_PORT,  ENC_DT_PIN,  1);

    AFIO->EXTICR[0] = (AFIO->EXTICR[0] & ~(0xFU << 4)) | (0x0U << 4);
    EXTI->IMR  |= (1U << 1);
    EXTI->RTSR &= ~(1U << 1);
    EXTI->FTSR |= (1U << 1);
    NVIC_EnableIRQ(EXTI1_IRQn);

    GPIO_PinMode(ENC_SW_PORT, ENC_SW_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_SW_PORT, ENC_SW_PIN, 1);
    GPIO_PinMode(BUZ_PORT, BUZ_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);

    pwm_init();
    I2C1_Init();
    LCD_Init();

    /* ── Startup routine (3 sec) ─────────────────────────────────────────
     * - Display: "Physiofix.pro"
     * - LED PC13 flashes
     * - Buzzer: P and F in Morse
     *   P = .--.   F = ..-.
     */
    {
        uint8_t  i;
        uint32_t t;

        /* LED pin */
        GPIO_PinMode(GPIOC, 13U, GPIO_MODE_OUTPUT_PP_50MHZ);
        GPIO_WritePin(GPIOC, 13U, 1);

        /* Display */
        LCD_SetCursor(0, 1); LCD_Print("Physiofix.pro");

        /* Welcome sound: be be be beeeep */
        buzz_tone(1000, 80);  Delay_ms(80);
        buzz_tone(1000, 80);  Delay_ms(80);
        buzz_tone(1000, 80);  Delay_ms(80);
        buzz_tone(1000, 500);

        /* Flash LED for remaining time up to 3 sec */
        t = Delay_GetTick();
        i = 0;
        while ((Delay_GetTick() - t) < 1000U) {
            GPIO_WritePin(GPIOC, 13U, i & 1U);
            i++;
            Delay_ms(100);
        }
        GPIO_WritePin(GPIOC, 13U, 1);   /* LED off */
        LCD_Clear();
    }

    show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);

    while (1) {

        /* ── Running ──────────────────────────────────────────────────── */
        if (running) {
            uint32_t now = Delay_GetTick();

            /* PC13 slow breath: full cycle = 2000ms, software PWM period = 20ms
             * duty goes 0->100->0 over 2000ms → step every 20ms */
            {
                static uint32_t led_pwm_t   = 0;
                static uint32_t led_step_t  = 0;
                static uint8_t  led_duty    = 0;
                static uint8_t  led_rising  = 1;
                uint32_t led_on_ms;

                /* advance brightness step every 20ms */
                if ((now - led_step_t) >= 20U) {
                    led_step_t = now;
                    if (led_rising) { led_duty++; if (led_duty >= 100U) led_rising = 0; }
                    else            { if (led_duty == 0U) led_rising = 1; else led_duty--; }
                }

                /* 20ms software PWM cycle (PC13 active LOW) */
                led_on_ms = (uint32_t)led_duty * 20U / 100U;
                if ((now - led_pwm_t) < led_on_ms)
                    GPIO_WritePin(GPIOC, 13U, 0);   /* ON */
                else
                    GPIO_WritePin(GPIOC, 13U, 1);   /* OFF */
                if ((now - led_pwm_t) >= 20U) led_pwm_t = now;
            }

            if ((now - last_sec) >= 1000U) {
                last_sec = now;
                if (rem_sec > 0U) rem_sec--;
                show_running(mode_sel, pwr, rem_sec);
            }
            if (rem_sec == 0U) {
                running = 0; pwm_off();
                GPIO_WritePin(GPIOC, 13U, 1);   /* LED off */
                buzz_tone(800,100); Delay_ms(300);
                buzz_tone(800,300); Delay_ms(100); buzz_tone(800,100); Delay_ms(300);
                buzz_tone(800,300); Delay_ms(100); buzz_tone(800,100); Delay_ms(100); buzz_tone(800,100);
                show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
                continue;
            }
            if (mode_sel == MODE_CONT) {
                pwm_set_pct(pwr);
            } else {
                uint32_t period = pulse_on
                    ? (uint32_t)freq_on_ms[freq_sel]
                    : (uint32_t)freq_off_ms[freq_sel];
                if ((now - pulse_t) >= period) {
                    pulse_t = now; pulse_on = !pulse_on;
                    if (pulse_on) pwm_set_pct(pwr); else pwm_off();
                }
            }
            btn = read_button();
            if (btn == BTN_SHORT) {
                running = 0; pwm_off();
                GPIO_WritePin(GPIOC, 13U, 1);   /* LED off */
                beep(200);
                show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
            }
            continue;
        }

        /* ── Set time ─────────────────────────────────────────────────── */
        if (set_time) {
            enc = enc_read();
            if (enc > 0)      { if (time_min < TIME_MAX) time_min++; show_set_time(time_min); }
            else if (enc < 0) { if (time_min > TIME_MIN) time_min--; show_set_time(time_min); }
            else {
                btn = read_button();
                if (btn != BTN_NONE) {
                    set_time = 0; beep(100);
                    show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
                }
            }
            continue;
        }

        /* ── Set power ────────────────────────────────────────────────── */
        if (set_power) {
            enc = enc_read();
            if (enc > 0)      { if (pwr < PWR_MAX) pwr++; show_set_power(pwr); }
            else if (enc < 0) { if (pwr > PWR_MIN) pwr--; show_set_power(pwr); }
            else {
                btn = read_button();
                if (btn != BTN_NONE) {
                    set_power = 0; beep(100);
                    show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
                }
            }
            continue;
        }

        /* ── Set freq (after pulsed chosen) ───────────────────────────── */
        if (set_freq) {
            enc = enc_read();
            btn = read_button();
            if (enc > 0) {
                freq_sel = (uint8_t)((freq_sel + 1U) % FREQ_COUNT);
                beep(20); show_sub(freq_strs, FREQ_COUNT, freq_sel);
            } else if (enc < 0) {
                freq_sel = (uint8_t)((freq_sel + FREQ_COUNT - 1U) % FREQ_COUNT);
                beep(20); show_sub(freq_strs, FREQ_COUNT, freq_sel);
            } else if (btn == BTN_SHORT || btn == BTN_LONG) {
                set_freq = 0; beep(100);
                show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
            }
            continue;
        }

        /* ── Idle ─────────────────────────────────────────────────────── */
        enc = enc_read();
        btn = read_button();

        if (!in_sub) {
            if (enc > 0) {
                idle_sel = (uint8_t)((idle_sel + 1U) % IDLE_CELLS);
                beep(20); show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
            } else if (enc < 0) {
                idle_sel = (uint8_t)((idle_sel + IDLE_CELLS - 1U) % IDLE_CELLS);
                beep(20); show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
            } else if (btn == BTN_SHORT) {
                if (idle_sel == CELL_START) {
                    rem_sec  = (uint32_t)time_min * 60U;
                    last_sec = Delay_GetTick(); pulse_t = Delay_GetTick();
                    pulse_on = 1; running = 1; beep(300);
                    LCD_Clear(); show_running(mode_sel, pwr, rem_sec);
                } else if (idle_sel == CELL_TIME) {
                    set_time = 1; beep(100); show_set_time(time_min);
                } else if (idle_sel == CELL_POWER) {
                    set_power = 1; beep(100); show_set_power(pwr);
                } else if (idle_sel == CELL_MODE) {
                    in_sub = 1; sub_sel = mode_sel;
                    beep(100); show_sub(mode_strs, MODE_COUNT, sub_sel);
                }
            }
        } else {
            /* Mode submenu */
            if (enc > 0) {
                sub_sel = (uint8_t)((sub_sel + 1U) % MODE_COUNT);
                beep(20); show_sub(mode_strs, MODE_COUNT, sub_sel);
            } else if (enc < 0) {
                sub_sel = (uint8_t)((sub_sel + MODE_COUNT - 1U) % MODE_COUNT);
                beep(20); show_sub(mode_strs, MODE_COUNT, sub_sel);
            } else if (btn == BTN_SHORT) {
                mode_sel = sub_sel;
                in_sub = 0; beep(100);
                if (mode_sel == MODE_PULSED) {
                    /* open freq submenu */
                    set_freq = 1;
                    show_sub(freq_strs, FREQ_COUNT, freq_sel);
                } else {
                    show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
                }
            } else if (btn == BTN_LONG) {
                in_sub = 0; beep(150);
                show_idle(idle_sel, mode_sel, pwr, time_min, freq_sel);
            }
        }
    }
}
