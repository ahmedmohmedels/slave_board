#include "stm32f103xx.h"
#include "gpio.h"
#include "delay.h"
#include "i2c.h"
#include "lcd1602.h"

#define ENC_CLK_PORT  GPIOA
#define ENC_CLK_PIN   1U
#define ENC_DT_PORT   GPIOA
#define ENC_DT_PIN    2U
#define ENC_SW_PORT   GPIOB
#define ENC_SW_PIN    0U
#define BUZ_PORT      GPIOB
#define BUZ_PIN       1U

#define DEBOUNCE_MS   30U
#define LONG_PRESS_MS 2000U

/* ── Buzzer ─────────────────────────────────────────────────────────────── */
static void beep(uint32_t dur_ms) {
    uint32_t i;
    uint32_t cycles = (dur_ms * 1000U) / (500U * 2U);
    for (i = 0; i < cycles; i++) {
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 1); Delay_us(500);
        GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0); Delay_us(500);
    }
}

/* ── Encoder ────────────────────────────────────────────────────────────── */
#define ENC_NONE   0
#define ENC_CW     1   /* clockwise     = next */
#define ENC_CCW    2   /* counterclockwise = prev */
#define BTN_NONE   0
#define BTN_SHORT  1
#define BTN_LONG   2

static uint8_t last_clk = 1;

static uint8_t read_encoder(void) {
    uint8_t clk = GPIO_ReadPin(ENC_CLK_PORT, ENC_CLK_PIN);
    uint8_t dt;

    if (clk == last_clk) return ENC_NONE;   /* no change */

    Delay_us(500);   /* small settle */
    clk = GPIO_ReadPin(ENC_CLK_PORT, ENC_CLK_PIN);
    if (clk == last_clk) return ENC_NONE;

    dt = GPIO_ReadPin(ENC_DT_PORT, ENC_DT_PIN);
    last_clk = clk;

    if (clk == 0) {
        /* falling edge on CLK */
        return (dt != clk) ? ENC_CW : ENC_CCW;
    }
    return ENC_NONE;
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

/* ── Menu data ──────────────────────────────────────────────────────────── */
#define MAIN_ITEMS  4

static const char *main_labels[MAIN_ITEMS] = {
    "TIME  ", "MODE  ", "FREQ  ", "SETNG "
};

#define TIME_ITEMS  6
#define MODE_ITEMS  2
#define FREQ_ITEMS  6
#define SET_ITEMS   1

static const char *time_items[TIME_ITEMS] = {" 5 min","10 min","15 min","20 min","25 min","30 min"};
static const char *mode_items[MODE_ITEMS] = {"Contin","Pulsed"};
static const char *freq_items[FREQ_ITEMS] = {"  1:4 ","  1:3 ","  1:2 ","  2:1 ","  3:1 ","  4:1 "};
static const char *set_items[SET_ITEMS]   = {"      "};

static const char  **sub_menus[MAIN_ITEMS]   = {time_items, mode_items, freq_items, set_items};
static const uint8_t sub_counts[MAIN_ITEMS]  = {TIME_ITEMS, MODE_ITEMS, FREQ_ITEMS, SET_ITEMS};

/* ── Display ────────────────────────────────────────────────────────────── */
static void print_cell(const char *label, uint8_t selected) {
    if (selected) { LCD_Print("["); LCD_Print(label); LCD_Print("]"); }
    else          { LCD_Print(" "); LCD_Print(label); LCD_Print(" "); }
}

static void show_main(uint8_t sel) {
    LCD_Clear();
    LCD_SetCursor(0, 0); print_cell(main_labels[0], sel == 0);
    LCD_SetCursor(0, 8); print_cell(main_labels[1], sel == 1);
    LCD_SetCursor(1, 0); print_cell(main_labels[2], sel == 2);
    LCD_SetCursor(1, 8); print_cell(main_labels[3], sel == 3);
}

static void show_sub(uint8_t menu, uint8_t sel) {
    uint8_t count = sub_counts[menu];
    const char **items = sub_menus[menu];
    uint8_t top = (sel / 2U) * 2U;
    if (top + 1U >= count && count >= 2U) top = (uint8_t)(count - 2U);
    LCD_Clear();
    LCD_SetCursor(0, 4); print_cell(items[top], sel == top);
    if ((uint8_t)(top + 1U) < count) {
        LCD_SetCursor(1, 4); print_cell(items[top + 1U], sel == (uint8_t)(top + 1U));
    }
}

/* ── Main ───────────────────────────────────────────────────────────────── */
int main(void) {
    uint8_t main_sel = 0;
    uint8_t sub_sel  = 0;
    uint8_t in_sub   = 0;
    uint8_t enc;
    uint8_t btn;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN;

    /* Encoder CLK + DT — input pull-up */
    GPIO_PinMode(ENC_CLK_PORT, ENC_CLK_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_CLK_PORT, ENC_CLK_PIN, 1);
    GPIO_PinMode(ENC_DT_PORT,  ENC_DT_PIN,  GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_DT_PORT,  ENC_DT_PIN,  1);

    /* Button SW — input pull-up */
    GPIO_PinMode(ENC_SW_PORT, ENC_SW_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(ENC_SW_PORT, ENC_SW_PIN, 1);

    /* Buzzer */
    GPIO_PinMode(BUZ_PORT, BUZ_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);

    I2C1_Init();
    LCD_Init();
    show_main(main_sel);

    while (1) {
        enc = read_encoder();
        btn = read_button();

        if (!in_sub) {
            if (enc == ENC_CW) {
                main_sel = (uint8_t)((main_sel + 1U) % MAIN_ITEMS);
                beep(20);
                show_main(main_sel);
            } else if (enc == ENC_CCW) {
                main_sel = (uint8_t)((main_sel + MAIN_ITEMS - 1U) % MAIN_ITEMS);
                beep(20);
                show_main(main_sel);
            } else if (btn == BTN_SHORT) {
                in_sub = 1; sub_sel = 0;
                beep(100);
                show_sub(main_sel, sub_sel);
            } else if (btn == BTN_LONG) {
                /* already on main, ignore */
            }
        } else {
            if (enc == ENC_CW) {
                sub_sel = (uint8_t)((sub_sel + 1U) % sub_counts[main_sel]);
                beep(20);
                show_sub(main_sel, sub_sel);
            } else if (enc == ENC_CCW) {
                sub_sel = (uint8_t)((sub_sel + sub_counts[main_sel] - 1U) % sub_counts[main_sel]);
                beep(20);
                show_sub(main_sel, sub_sel);
            } else if (btn == BTN_SHORT) {
                /* confirm selection — stay in sub for now, just beep */
                beep(100);
            } else if (btn == BTN_LONG) {
                in_sub = 0;
                beep(150);
                show_main(main_sel);
            }
        }
    }
}
