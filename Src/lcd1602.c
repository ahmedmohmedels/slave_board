#include "lcd1602.h"
#include "i2c.h"
#include "delay.h"

/*
 * PCF8574 backpack pin mapping (standard):
 *   P7 P6 P5 P4 P3  P2  P1  P0
 *   D7 D6 D5 D4 BL  EN  RW  RS
 */
#define LCD_BL   (1U << 3)   /* backlight */
#define LCD_EN   (1U << 2)
#define LCD_RW   (1U << 1)
#define LCD_RS   (1U << 0)

static uint8_t s_bl = LCD_BL;   /* backlight on by default */

static void lcd_i2c_write(uint8_t byte) {
    I2C1_Write(LCD_ADDR, &byte, 1);
}

/* Pulse EN to latch 4-bit nibble */
static void lcd_pulse(uint8_t data) {
    lcd_i2c_write(data | LCD_EN);
    Delay_us(1);
    lcd_i2c_write(data & ~LCD_EN);
    Delay_us(50);
}

/* Send one nibble */
static void lcd_nibble(uint8_t nibble, uint8_t rs) {
    uint8_t data = (nibble << 4) | s_bl | rs;
    lcd_pulse(data);
}

/* Send full byte as two nibbles */
static void lcd_send(uint8_t byte, uint8_t rs) {
    lcd_nibble(byte >> 4, rs);
    lcd_nibble(byte & 0x0F, rs);
}

static void lcd_cmd(uint8_t cmd) { lcd_send(cmd, 0); }
static void lcd_data(uint8_t ch)  { lcd_send(ch,  LCD_RS); }

void LCD_Init(void) {
    Delay_ms(50);

    /* Init sequence for 4-bit mode */
    lcd_nibble(0x03, 0); Delay_ms(5);
    lcd_nibble(0x03, 0); Delay_us(150);
    lcd_nibble(0x03, 0); Delay_us(150);
    lcd_nibble(0x02, 0); Delay_us(150);   /* set 4-bit mode */

    lcd_cmd(0x28);   /* 4-bit, 2 lines, 5x8 font */
    lcd_cmd(0x0C);   /* display on, cursor off */
    lcd_cmd(0x06);   /* entry mode: increment, no shift */
    lcd_cmd(0x01);   /* clear */
    Delay_ms(2);
}

void LCD_Clear(void) {
    lcd_cmd(0x01);
    Delay_ms(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0) ? (0x80U + col) : (0xC0U + col);
    lcd_cmd(addr);
}

void LCD_Print(const char *str) {
    while (*str) lcd_data((uint8_t)*str++);
}
