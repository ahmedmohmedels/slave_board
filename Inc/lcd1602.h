#ifndef LCD1602_H
#define LCD1602_H

#include "stm32f103xx.h"

#define LCD_ADDR  0x27U   /* Try 0x3F if blank */

void LCD_Init(void);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(const char *str);

#endif
