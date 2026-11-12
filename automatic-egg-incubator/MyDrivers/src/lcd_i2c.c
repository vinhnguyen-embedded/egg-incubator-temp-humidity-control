#include "lcd_i2c.h"
#include "stdio.h"
extern I2C_HandleTypeDef hi2c2;

#define LCD_ADDR        (0x27 << 1)
#define LCD_RS          0x01
#define LCD_RW          0x02
#define LCD_EN          0x04
#define LCD_BACKLIGHT   0x08

/* =====================================================
 * G?i 1 byte t?i PCF8574 qua I2C
 * ===================================================== */
static void LCD_I2C_Write(uint8_t data)
{
    HAL_I2C_Master_Transmit(
        &hi2c2,
        LCD_ADDR,
        &data,
        1,
        HAL_MAX_DELAY
    );
}


/* =====================================================
 * T?o xung Enable
 * LCD nh?n d? li?u t?i c?nh xu?ng c?a EN
 * ===================================================== */
static void LCD_PulseEnable(uint8_t data)
{
    LCD_I2C_Write(data | LCD_EN);
    HAL_Delay(1);

    LCD_I2C_Write(data & ~LCD_EN);
    HAL_Delay(1);
}


/* =====================================================
 * G?i 4 bit t?i LCD
 * ===================================================== */
static void LCD_Send4Bits(uint8_t nibble, uint8_t control)
{
    uint8_t data;

    data = (nibble & 0xF0)
         | control
         | LCD_BACKLIGHT;

    LCD_I2C_Write(data);

    LCD_PulseEnable(data);
}


/* =====================================================
 * G?i command t?i LCD
 * RS = 0
 * ===================================================== */
static void LCD_SendCommand(uint8_t cmd)
{
    /* G?i 4 bit cao */
    LCD_Send4Bits(cmd & 0xF0, 0);

    /* G?i 4 bit th?p */
    LCD_Send4Bits((cmd << 4) & 0xF0, 0);

    HAL_Delay(2);
}


/* =====================================================
 * G?i d? li?u kı t? t?i LCD
 * RS = 1
 * ===================================================== */
static void LCD_SendData(uint8_t data)
{
    /* G?i 4 bit cao */
    LCD_Send4Bits(data & 0xF0, LCD_RS);

    /* G?i 4 bit th?p */
    LCD_Send4Bits((data << 4) & 0xF0, LCD_RS);
}


/* =====================================================
 * Kh?i t?o LCD
 * ===================================================== */
void LCD_Init(void)
{
    HAL_Delay(50);

    /* Ğua LCD v? tr?ng thái kh?i t?o */
    LCD_Send4Bits(0x30, 0);
    HAL_Delay(5);

    LCD_Send4Bits(0x30, 0);
    HAL_Delay(1);

    LCD_Send4Bits(0x30, 0);
    HAL_Delay(1);

    /* Chuy?n sang ch? d? 4 bit */
    LCD_Send4Bits(0x20, 0);
    HAL_Delay(1);

    /* 4 bit, 2 dòng, font 5x8 */
    LCD_SendCommand(0x28);

    /* Display ON, cursor OFF, blink OFF */
    LCD_SendCommand(0x0C);

    /* Cursor tang sang ph?i */
    LCD_SendCommand(0x06);

    /* Xóa màn hình */
    LCD_Clear();
}


/* =====================================================
 * Xóa LCD
 * ===================================================== */
void LCD_Clear(void)
{
    LCD_SendCommand(0x01);
    HAL_Delay(2);
}

void LCD_SendFloat1(float number)
{
    int integer_part;
    int decimal_part;

    /* Làm tròn 1 ch? s? th?p phân */
    if (number >= 0)
    {
        number += 0.05f;
    }
    else
    {
        number -= 0.05f;
    }

    integer_part = (int)number;

    decimal_part = (int)((number - integer_part) * 10);

    if (decimal_part < 0)
    {
        decimal_part = -decimal_part;
    }

    LCD_SendNumber(integer_part);
    LCD_SendString(".");
    LCD_SendNumber(decimal_part);
}

/* =====================================================
 * Ğ?t v? trí con tr?
 *
 * row = 0 : dòng 1
 * row = 1 : dòng 2
 * ===================================================== */
void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t address;

    if (row == 0)
    {
        address = 0x00 + col;
    }
    else
    {
        address = 0x40 + col;
    }

    LCD_SendCommand(0x80 | address);
}


/* =====================================================
 * G?i chu?i
 * ===================================================== */
void LCD_SendString(char *str)
{
    while (*str != '\0')
    {
        LCD_SendData((uint8_t)*str);
        str++;
    }
}


/* =====================================================
 * Hi?n th? s? nguyên
 * ===================================================== */
void LCD_SendNumber(int number)
{
    char buffer[16];

    sprintf(buffer, "%d", number);

    LCD_SendString(buffer);
}


/* =====================================================
 * Hi?n th? s? th?c
 * ===================================================== */
void LCD_SendFloat(float number, uint8_t decimal)
{
    char buffer[20];

    sprintf(buffer, "%.*f", decimal, number);

    LCD_SendString(buffer);
}
