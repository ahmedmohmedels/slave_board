#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"
#include "i2c.h"
#include "lcd1602.h"

#define BTN_PORT   GPIOB
#define BTN_PIN    0U
#define BUZ_PORT   GPIOB
#define BUZ_PIN    1U

#define LONG_PRESS_MS  2000U
#define DEBOUNCE_MS    30U

/* ── Buzzer ─────────────────────────────────────────────────────────────── */
static void beep(uint32_t dur_ms) {
    uint32_t half_us = 500000U / 1000U;   /* 1kHz */
    uint32_t cycles  = (dur_ms * 1000U) / (half_us * 2U);
    uint32_t i;
    for (i = 0; i < cycles; i++) {
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 1); Delay_us(half_us);
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0); Delay_us(half_us);
    }
}

/* ── Button ─────────────────────────────────────────────────────────────── */
#define BTN_NONE   0
#define BTN_SHORT  1
#define BTN_LONG   2

static uint8_t read_button(void) {
    uint32_t held;
    /* wait for press */
    if (GPIO_ReadPin(BTN_PORT, BTN_PIN) != 0U) return BTN_NONE;
    Delay_ms(DEBOUNCE_MS);
    if (GPIO_ReadPin(BTN_PORT, BTN_PIN) != 0U) return BTN_NONE;

    /* measure hold time */
    held = 0;
    while (GPIO_ReadPin(BTN_PORT, BTN_PIN) == 0U) {
        Delay_ms(10);
        held += 10;
    }
    Delay_ms(DEBOUNCE_MS);

    if (held >= LONG_PRESS_MS) return BTN_LONG;
    return BTN_SHORT;
}

/* ── Menu data ──────────────────────────────────────────────────────────── */
#define MAIN_ITEMS  4

static const char *main_labels[MAIN_ITEMS] = {
    "1-Time", "2-Mode", "3-Freq", "4-Setting"
};

/* Sub-menu item counts */
#define TIME_ITEMS  6
#define MODE_ITEMS  2
#define FREQ_ITEMS  6
#define SET_ITEMS   1   /* placeholder */

static const char *time_items[TIME_ITEMS]  = {"5 min","10 min","15 min","20 min","25 min","30 min"};
static const char *mode_items[MODE_ITEMS]  = {"Continuous","Pulsed"};
static const char *freq_items[FREQ_ITEMS]  = {"1:4","1:3","1:2","2:1","3:1","4:1"};
static const char *set_items[SET_ITEMS]    = {"(empty)"};

static const char **sub_menus[MAIN_ITEMS]   = {time_items, mode_items, freq_items, set_items};
static const uint8_t sub_counts[MAIN_ITEMS] = {TIME_ITEMS, MODE_ITEMS, FREQ_ITEMS, SET_ITEMS};

/* ── Display helpers ────────────────────────────────────────────────────── */

/* Show two consecutive items, cursor '>' on selected row */
static void show_list(const char **items, uint8_t count, uint8_t sel) {
    uint8_t top;
    LCD_Clear();

    /* keep selected item visible: top = sel if sel is even, sel-1 if odd */
    if (sel < count - 1)
        top = sel;
    else
        top = (count > 1) ? (uint8_t)(count - 2) : 0;

    /* row 0 */
    LCD_SetCursor(0, 0);
    if (sel == top) LCD_Print(">"); else LCD_Print(" ");
    LCD_SetCursor(0, 1);
    LCD_Print(items[top]);

    /* row 1 */
    if ((uint8_t)(top + 1) < count) {
        LCD_SetCursor(1, 0);
        if (sel == (uint8_t)(top + 1)) LCD_Print(">"); else LCD_Print(" ");
        LCD_SetCursor(1, 1);
        LCD_Print(items[top + 1]);
    }
}

/* ── Main ───────────────────────────────────────────────────────────────── */
int main(void) {
    uint8_t main_sel = 0;
    uint8_t sub_sel  = 0;
    uint8_t in_sub   = 0;
    uint8_t btn;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN;

    GPIO_PinMode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(BTN_PORT, BTN_PIN, 1);
    GPIO_PinMode(BUZ_PORT, BUZ_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);

    I2C1_Init();
    LCD_Init();

    /* Initial display */
    show_list(main_labels, MAIN_ITEMS, main_sel);

    while (1) {
        btn = read_button();
        if (btn == BTN_NONE) continue;

        if (!in_sub) {
            if (btn == BTN_SHORT) {
                /* move cursor */
                main_sel = (uint8_t)((main_sel + 1) % MAIN_ITEMS);
                beep(30);
                show_list(main_labels, MAIN_ITEMS, main_sel);
            } else {
                /* enter sub-menu */
                in_sub  = 1;
                sub_sel = 0;
                beep(150);
                show_list(sub_menus[main_sel], sub_counts[main_sel], sub_sel);
            }
        } else {
            if (btn == BTN_SHORT) {
                /* move through sub-menu */
                sub_sel = (uint8_t)((sub_sel + 1) % sub_counts[main_sel]);
                beep(30);
                show_list(sub_menus[main_sel], sub_counts[main_sel], sub_sel);
            } else {
                /* back to main */
                in_sub = 0;
                beep(150);
                show_list(main_labels, MAIN_ITEMS, main_sel);
            }
        }
    }
}
