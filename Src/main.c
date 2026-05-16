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
    uint32_t half_us = 500U;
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
    if (GPIO_ReadPin(BTN_PORT, BTN_PIN) != 0U) return BTN_NONE;
    Delay_ms(DEBOUNCE_MS);
    if (GPIO_ReadPin(BTN_PORT, BTN_PIN) != 0U) return BTN_NONE;
    held = 0;
    while (GPIO_ReadPin(BTN_PORT, BTN_PIN) == 0U) { Delay_ms(10); held += 10; }
    Delay_ms(DEBOUNCE_MS);
    return (held >= LONG_PRESS_MS) ? BTN_LONG : BTN_SHORT;
}

/* ── Menu data ──────────────────────────────────────────────────────────── */
#define MAIN_ITEMS  4

/* Fixed 6-char labels so both columns align on 16-char display
   Layout per row: [LABEL1] [LABEL2]  = 8+8 = 16 chars
   Each cell: '[' + 6 chars + ']' = 8 chars                     */
static const char *main_labels[MAIN_ITEMS] = {
    "TIME  ", "MODE  ", "FREQ  ", "SETNG "
};

#define TIME_ITEMS  6
#define MODE_ITEMS  2
#define FREQ_ITEMS  6
#define SET_ITEMS   1

static const char *time_items[TIME_ITEMS]  = {" 5 min", "10 min", "15 min", "20 min", "25 min", "30 min"};
static const char *mode_items[MODE_ITEMS]  = {"Contin", "Pulsed"};
static const char *freq_items[FREQ_ITEMS]  = {"  1:4 ", "  1:3 ", "  1:2 ", "  2:1 ", "  3:1 ", "  4:1 "};
static const char *set_items[SET_ITEMS]    = {"      "};

static const char **sub_menus[MAIN_ITEMS]   = {time_items, mode_items, freq_items, set_items};
static const uint8_t sub_counts[MAIN_ITEMS] = {TIME_ITEMS, MODE_ITEMS, FREQ_ITEMS, SET_ITEMS};

/* ── Display ────────────────────────────────────────────────────────────── */

/* Print one 8-char cell: [LABEL] if selected, else  LABEL  */
static void print_cell(const char *label, uint8_t selected) {
    if (selected) {
        LCD_Print("[");
        LCD_Print(label);
        LCD_Print("]");
    } else {
        LCD_Print(" ");
        LCD_Print(label);
        LCD_Print(" ");
    }
}

/* Main screen: 2x2 grid
   Row0: item0  item1
   Row1: item2  item3   */
static void show_main(uint8_t sel) {
    LCD_Clear();
    LCD_SetCursor(0, 0); print_cell(main_labels[0], sel == 0);
    LCD_SetCursor(0, 8); print_cell(main_labels[1], sel == 1);
    LCD_SetCursor(1, 0); print_cell(main_labels[2], sel == 2);
    LCD_SetCursor(1, 8); print_cell(main_labels[3], sel == 3);
}

/* Sub-menu: show 2 items per screen, selected gets [] */
static void show_sub(uint8_t menu, uint8_t sel) {
    uint8_t count = sub_counts[menu];
    const char **items = sub_menus[menu];
    uint8_t top;

    LCD_Clear();

    /* scroll: keep sel visible */
    top = (sel / 2U) * 2U;   /* round down to even index */
    if (top + 1U >= count) top = (count >= 2U) ? (uint8_t)(count - 2U) : 0U;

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
    uint8_t btn;

    Delay_Init();

    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN;
    GPIO_PinMode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT_PUPD);
    GPIO_WritePin(BTN_PORT, BTN_PIN, 1);
    GPIO_PinMode(BUZ_PORT, BUZ_PIN, GPIO_MODE_OUTPUT_PP_50MHZ);
    GPIO_WritePin(BUZ_PORT, BUZ_PIN, 0);

    I2C1_Init();
    LCD_Init();
    show_main(main_sel);

    while (1) {
        btn = read_button();
        if (btn == BTN_NONE) continue;

        if (!in_sub) {
            if (btn == BTN_SHORT) {
                main_sel = (uint8_t)((main_sel + 1U) % MAIN_ITEMS);
                beep(30);
                show_main(main_sel);
            } else {
                in_sub = 1; sub_sel = 0;
                beep(150);
                show_sub(main_sel, sub_sel);
            }
        } else {
            if (btn == BTN_SHORT) {
                sub_sel = (uint8_t)((sub_sel + 1U) % sub_counts[main_sel]);
                beep(30);
                show_sub(main_sel, sub_sel);
            } else {
                in_sub = 0;
                beep(150);
                show_main(main_sel);
            }
        }
    }
}
