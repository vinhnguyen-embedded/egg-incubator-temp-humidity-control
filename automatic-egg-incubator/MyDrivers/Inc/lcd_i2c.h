#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "stm32f1xx_hal.h"

void LCD_Init(void);

void LCD_SendFloat1(float number);

void LCD_SetCursor(uint8_t row, uint8_t col);

void LCD_SendString(char *str);

void LCD_SendNumber(int number);

void LCD_Clear(void);

void LCD_SendFloat(float number, uint8_t decimal);

#endif
